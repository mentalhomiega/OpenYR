#!/usr/bin/env python3
"""Says what caused each wait of a network match, from the packet records its players kept.

    python -I scripts/packet_waits.py [--least 16] [--from-frame 60] PACKETS_A.BIN PACKETS_B.BIN ...

Start the game with -PACKETLOG, or set PacketLog=yes under [Options] in RA2MD.INI, and it writes a PACKETS_*.BIN file
to the Debug folder for each network match. Give the files of every player of one match. With one player's file alone,
only a lost packet that needs no answer and a late read on that machine can be told; every other wait is "unknown".

The clocks of the machines need not agree. A packet counts as late against the packets sent around the same time, by
the difference between the sender's and the receiver's clock readings.

The causes:
  lost packet    the first copy of the packet that ended the wait never arrived
  late packet    it arrived later than its neighbours did
  late read      it was there, but this machine did not read the socket (a slow frame or draw here)
  slow frame     the other player sent it late, after one long frame
  slow frames    the other player sent it late, after several frames over their time
  close pace     the other player sent it late with no slow frame: this machine runs ahead, at the look-ahead's edge
  slow redraw    the packet was in, and the wait went on until this machine finished a pass of its wait loop
  unknown        the file of the player it waited for is missing, or does not hold the packet

The record also holds what each slow frame spent its time on. A slow frame's line names the largest part, and a list at
the end adds the slow frames up by that part. "untimed" is time in none of the parts the game measures, and "wait" means
Windows woke the game late from its sleep at the end of the frame.

When the other player was itself waiting, the wait takes the cause of that wait, shown as "through player N".

--drops checks the answers against a relay's list of the packets it dropped (cncnet_tunnel_relay.py --drop-log).
--self-test checks the rules on made-up matches.
"""

import argparse
import bisect
import collections
import statistics
import struct
import sys

HEADER = struct.Struct("<8sIIIIQ")
RECORD = struct.Struct("<QBBBBIiI")
MAGIC = b"OYRPKTLG"
VERSION = 1
FRAME, SEND, RECEIVE, WAIT, FLUSH, PART, PART_NAME = 1, 2, 3, 4, 5, 6, 7
NOBODY = 0xFF
DATA_ACK, DATA_NOACK, ACK = 0, 1, 2
NEIGHBOURS = 50
CAUSES = ["lost packet", "late packet", "late read", "slow frame", "slow frames", "close pace", "slow redraw", "unknown"]

FrameMark = collections.namedtuple("FrameMark", "time frame max_ahead send_period rate")
Wait = collections.namedtuple("Wait", "time frame length longest_pass frame_peer order_peer")
Answer = collections.namedtuple("Answer", "cause detail through packet")
PartName = collections.namedtuple("PartName", "name parent group shared")
SlowFrame = collections.namedtuple("SlowFrame", "work part took processor")


class Log:
    """One player's record of a match."""

    def __init__(self, player, seed, start):
        self.player = player
        self.seed = seed
        self.start = start
        self.frames = []
        self.waits = []
        self.flushes = []
        self.part_names = {}
        self.parts = collections.defaultdict(dict)
        # By peer, then (code, packet number): when each copy was sent, or (when it was read, time since the last read).
        self.sent = collections.defaultdict(lambda: collections.defaultdict(list))
        self.read = collections.defaultdict(lambda: collections.defaultdict(list))
        self.sent_frame = collections.defaultdict(dict)
        self.sent_bytes = collections.Counter()

    def add(self, time, kind, peer, order_peer, code, number, frame, value):
        if kind == FRAME:
            self.frames.append(FrameMark(time, frame, number, value >> 16, value & 0xFFFF))
        elif kind == SEND:
            self.sent[peer][code, number].append(time)
            self.sent_frame[peer].setdefault((code, number), frame)
            self.sent_bytes[peer] += value
        elif kind == RECEIVE:
            self.read[peer][code, number].append((time, value))
        elif kind == WAIT:
            self.waits.append(Wait(time, frame, number, value, peer, order_peer))
        elif kind == FLUSH:
            self.flushes.append(value)
        elif kind == PART:
            self.parts[frame][code] = value / 1000
        elif kind == PART_NAME:
            name = struct.pack("<IiI", number, frame, value).rstrip(b"\0").decode("ascii", "replace")
            self.part_names[code] = PartName(name, order_peer if order_peer != NOBODY else None, peer & 0x7F, bool(peer & 0x80))

    def slow_frame(self, frame):
        """What a recorded slow frame spent its time on, in milliseconds, or None."""
        took = self.parts.get(frame)
        if not took:
            return None
        named = {(self.part_names[part].group, self.part_names[part].name): part for part in took if part in self.part_names}

        def time(group, name):
            return took.get(named.get((group, name)), 0.0)

        waited = time(0, "netwait")
        work = time(0, "frame") - waited
        tops = {}
        for (group, name), part in named.items():
            info = self.part_names[part]
            if info.parent is None and not info.shared and group < 2 and (group, name) not in ((0, "frame"), (0, "cpu"), (0, "netwait")):
                tops[part] = took[part] - (waited if name == "queue" else 0)
        untimed = work - sum(tops.values())
        if not tops or untimed >= max(tops.values()):
            return SlowFrame(work, "untimed", untimed, time(0, "cpu"))
        part = max(tops, key=tops.get)
        value = tops[part]
        path = []
        while part is not None:
            info = self.part_names[part]
            path.append(info.name if info.name != "total" else ("draw", "present")[info.group - 1])
            inner = [other for other in took if other in self.part_names and not self.part_names[other].shared
                     and self.part_names[other].parent == part]
            if (info.group, info.name) == (1, "total") and (2, "total") in named:
                inner.append(named[2, "total"])
            best = max(inner, key=took.get, default=None)
            part = best if best is not None and took[best] >= 0.6 * value else None
            if part is not None:
                value = took[part]
        for (group, name), other in named.items():
            if self.part_names[other].shared and self.part_names[other].parent is not None and path[0] == "logic" and took[other] >= 0.5 * value:
                path.append(f"with {name}")
        return SlowFrame(work, " > ".join(path), value, time(0, "cpu"))


def read_log(path):
    with open(path, "rb") as file:
        data = file.read()
    if len(data) < HEADER.size:
        raise ValueError(f"{path}: too short to be a packet record")
    magic, version, record_size, player, seed, start = HEADER.unpack_from(data)
    if magic != MAGIC:
        raise ValueError(f"{path}: not a packet record")
    if version != VERSION or record_size != RECORD.size:
        raise ValueError(f"{path}: version {version} is not the version {VERSION} this script reads")
    log = Log(player, seed, start)
    # A game that was stopped can leave part of a record at the end.
    end = HEADER.size + (len(data) - HEADER.size) // RECORD.size * RECORD.size
    for fields in RECORD.iter_unpack(data[HEADER.size:end]):
        log.add(*fields)
    return log


class Link:
    """The packets one player sent to another, with both players' records."""

    def __init__(self, sender, receiver):
        self.sent = sender.sent[receiver.player]
        self.read = receiver.read[sender.player]
        self.frame = sender.sent_frame[receiver.player]
        self.data = sorted((times[0], key) for key, times in self.sent.items() if key[0] != ACK)
        self.data_frames = [self.frame[key] for _, key in self.data]
        self.numbers = sorted(key[1] for key in self.sent if key[0] == DATA_ACK)
        clean = [(self.sent[key][0], self.read[key][0][0] - self.sent[key][0])
                 for _, key in self.data if len(self.sent[key]) == 1 and self.read.get(key)]
        self.clean_times = [time for time, _ in clean]
        self.trips = [trip for _, trip in clean]

    def around(self, time):
        """Clock differences of the packets sent around a time, or an empty list."""
        middle = bisect.bisect_left(self.clean_times, time)
        first = max(0, min(middle - NEIGHBOURS, len(self.trips) - 2 * NEIGHBOURS - 1))
        return self.trips[first:first + 2 * NEIGHBOURS + 1]

    def usual(self, time):
        near = self.around(time)
        return statistics.median(near) if near else None

    def first_copy_lost(self, key):
        arrivals = self.read.get(key)
        if not arrivals:
            return True
        copies = self.sent[key]
        if len(copies) < 2 or len(arrivals) >= len(copies):
            return False
        # A read that is too early to be the second copy is the first one.
        near = self.around(copies[0])
        return bool(near) and arrivals[0][0] >= copies[1] + min(near)

    def usable(self, key):
        """When the receiver could use a packet and which packet that hung on. Packets with orders are used in order."""
        if key[0] == DATA_NOACK:
            arrivals = self.read.get(key)
            return (arrivals[0][0], key) if arrivals else (None, key)
        latest = (0, key)
        place = bisect.bisect_right(self.numbers, key[1])
        for number in self.numbers[max(0, place - 64):place]:
            arrivals = self.read.get((DATA_ACK, number))
            if not arrivals:
                return None, (DATA_ACK, number)
            latest = max(latest, (arrivals[0][0], (DATA_ACK, number)))
        return latest


class Match:
    def __init__(self, logs):
        self.logs = {log.player: log for log in logs}
        if len(self.logs) != len(logs):
            raise ValueError("two files are from the same player; give one file for each player of one match")
        if len({log.seed for log in logs}) != 1:
            raise ValueError("the files are from different matches")
        self.links = {(sender.player, receiver.player): Link(sender, receiver)
                      for sender in logs for receiver in logs if sender is not receiver}
        self.frame_times = {log.player: [mark.time for mark in log.frames] for log in logs}
        self.wait_time = {}
        for log in logs:
            totals = collections.Counter()
            for wait in log.waits:
                totals[wait.frame] += wait.length
            self.wait_time[log.player] = totals

    def mark(self, player, time):
        place = bisect.bisect_right(self.frame_times[player], time) - 1
        return self.logs[player].frames[place] if place >= 0 else None

    def frame_packet(self, link, wait, needed):
        """The first packet that told of the needed frame, and when one that did could be used."""
        culprit = None
        ready = None
        # Frame numbers rise with the time a packet was sent.
        for sent, key in link.data[bisect.bisect_left(link.data_frames, needed):]:
            usable, hung_on = link.usable(key)
            if culprit is None:
                culprit = hung_on
                limit = sent + wait.length + 2000000
            if usable is not None and (ready is None or usable < ready):
                ready = usable
            if sent > limit:
                break
        return culprit, ready

    def order_packet(self, link, wait):
        """The packet with orders that was read last in the wait."""
        finish = wait.time + wait.length
        best = (0, None)
        for (code, number), arrivals in link.read.items():
            if code == DATA_ACK and wait.time <= arrivals[0][0] <= finish and (code, number) in link.sent:
                best = max(best, (arrivals[0][0], (code, number)))
        return (best[1], best[0]) if best[1] else (None, None)

    def explain(self, player, wait, depth=0):
        peer = wait.frame_peer if wait.frame_peer != NOBODY else wait.order_peer
        if (peer, player) not in self.links:
            return self.explain_alone(player, wait, peer)
        link = self.links[peer, player]
        mark = self.mark(player, wait.time)

        culprit = ready = None
        if wait.frame_peer != NOBODY and mark:
            culprit, ready = self.frame_packet(link, wait, wait.frame - mark.max_ahead + 1)
        if wait.order_peer == peer:
            order, order_ready = self.order_packet(link, wait)
            if order and (ready is None or order_ready > ready):
                culprit, ready = order, order_ready
        usual = link.usual(link.sent[culprit][0]) if culprit else None
        if culprit is None or ready is None or usual is None:
            return Answer("unknown", f"player {peer}'s file does not hold the packet", None, None)

        finish = wait.time + wait.length
        sent = link.sent[culprit][0]
        due = sent + usual
        sender_part = max(0, min(due, finish) - wait.time)
        network_part = max(0, min(ready, finish) - max(due, wait.time))
        here_part = max(0, finish - max(ready, due, wait.time))
        largest = max(sender_part, network_part, here_part)

        if largest == here_part:
            return Answer("slow redraw", f"the longest pass took {wait.longest_pass / 1000:.0f} ms", None, culprit)
        if largest == network_part:
            name = f"packet {'O' if culprit[0] == DATA_ACK else 'F'}{culprit[1]} from player {peer}"
            if link.first_copy_lost(culprit):
                copies = len(link.sent[culprit])
                how = f"sent {copies} times" if copies > 1 else "a later packet took its place"
                return Answer("lost packet", f"{name}, {how}", None, culprit)
            unread = link.read[culprit][0][1] if link.read.get(culprit) else 0
            if unread >= network_part / 2:
                return Answer("late read", f"the socket was not read for {unread / 1000:.0f} ms", None, culprit)
            return Answer("late packet", f"{name}, {network_part / 1000:.0f} ms later than usual", None, culprit)
        return self.explain_sender(peer, sent, sender_part, depth, culprit)

    def explain_sender(self, peer, sent, late, depth, culprit):
        """Looks for what kept a player from sending a packet on time."""
        log = self.logs[peer]
        times = self.frame_times[peer]
        last = bisect.bisect_right(times, sent) - 1
        if last < 0:
            return Answer("unknown", f"player {peer}'s file starts too late", None, culprit)
        mark = log.frames[last]
        period = 1000000 / max(1, mark.rate)
        first = max(0, last - mark.max_ahead - mark.send_period)
        slow = [(times[place + 1] - times[place] - self.wait_time[peer][log.frames[place].frame] - period, log.frames[place].frame)
                for place in range(first, last)]
        over = [entry for entry in slow if entry[0] > 0]
        worst, worst_frame = max(over, default=(0, 0))
        total = sum(entry[0] for entry in over)
        begin = times[first]
        waits = [wait for wait in log.waits if begin <= wait.time < sent]
        waited = sum(wait.length for wait in waits)

        if waited >= late / 2 and waited > total and depth < 4:
            inner = self.explain(peer, max(waits, key=lambda wait: wait.length), depth + 1)
            if inner.cause != "close pace":
                return Answer(inner.cause, inner.detail, peer, inner.packet)
        if worst >= late / 2:
            detail = f"player {peer}'s frame {worst_frame} took {(worst + period) / 1000:.0f} ms"
            # A frame's record runs to the end of its loop, so the time after the network step of frame N can be in N or N + 1.
            slow = [entry for entry in (log.slow_frame(worst_frame), log.slow_frame(worst_frame + 1)) if entry]
            if slow:
                slow = max(slow, key=lambda entry: entry.work)
                detail += f", {slow.took:.0f} ms in {slow.part}"
                if slow.processor < slow.work / 2:
                    detail += f", with the processor for only {slow.processor:.0f} ms"
            return Answer("slow frame", detail, None, culprit)
        if total >= late / 2:
            return Answer("slow frames", f"player {peer} ran {total / 1000:.0f} ms over in {last - first} frames", None, culprit)
        return Answer("close pace", f"player {peer} was {late / 1000:.0f} ms behind", None, culprit)

    def explain_alone(self, player, wait, peer):
        """Tells what one player's own file can show."""
        finish = wait.time + wait.length
        arrivals = sorted((copies[0][0], key[1], copies[0][1]) for key, copies in self.logs[player].read[peer].items()
                          if key[0] == DATA_NOACK)
        times = [arrival[0] for arrival in arrivals]
        last = bisect.bisect_right(times, finish) - 1
        if last > 0 and times[last] >= wait.time:
            _, number, unread = arrivals[last]
            seen = {arrival[1] for arrival in arrivals[max(0, last - 20):last + 20]}
            before = max((arrival[1] for arrival in arrivals[max(0, last - 20):last] if arrival[1] < number), default=number - 1)
            missing = [lost for lost in range(before + 1, number) if lost not in seen]
            if missing:
                return Answer("lost packet", f"packet F{missing[0]} from player {peer} never arrived", None, (DATA_NOACK, missing[0]))
            if unread >= wait.length / 2:
                return Answer("late read", f"the socket was not read for {unread / 1000:.0f} ms", None, None)
        return Answer("unknown", f"needs player {peer}'s file", None, None)


def link_losses(link):
    """Packets, by key, of which fewer copies were read than sent, without the ones still on their way at the end."""
    if not link.data or not link.read:
        return {}
    first = min(copies[0][0] for copies in link.read.values())
    last = max(copies[-1][0] for copies in link.read.values())
    usual = statistics.median(link.trips) if link.trips else 0
    return {key: len(times) - len(link.read.get(key, [])) for key, times in link.sent.items()
            if key[0] != ACK and len(link.read.get(key, [])) < len(times)
            and times[0] + usual >= first and times[-1] + usual + 500000 < last}


def read_drops(path):
    """Reads lines of: microseconds, sender's tunnel number, receiver's tunnel number, code, packet number."""
    drops = collections.defaultdict(collections.Counter)
    with open(path, encoding="ascii") as file:
        for line in file:
            _, sender, receiver, code, number = line.split()
            drops[int(sender), int(receiver)][int(code), int(number)] += 1
    return drops


def check_drops(match, answers, path, out):
    """Compares what the records say was lost with what the relay dropped. Returns False when they disagree."""
    drops = read_drops(path)
    losses = {pair: link_losses(link) for pair, link in match.links.items()}
    good = True
    dropped_on = {}
    for pair, lost in sorted(losses.items()):
        # The relay knows tunnel numbers and the records player numbers, so the list that fits best is the link's own.
        way = max(drops, key=lambda one: len(lost.keys() & drops[one].keys()), default=None)
        dropped = drops[way] if way else collections.Counter()
        dropped_on[pair] = dropped
        wrong = [key for key, count in lost.items() if dropped[key] != count]
        good = good and not wrong
        out(f"relay check, player {pair[0]} to {pair[1]}: {len(lost) - len(wrong)} of {len(lost)} lost packets are on the relay's list")
    right = blamed = missed = 0
    for player, wait, answer in answers:
        if answer.packet is None or answer.cause == "unknown":
            continue
        waiting = answer.through if answer.through is not None else player
        peers = [pair[0] for pair in match.links if pair[1] == waiting and answer.packet in match.links[pair].sent]
        dropped = any(dropped_on[peer, waiting][answer.packet] for peer in peers)
        if answer.cause == "lost packet":
            blamed += 1
            right += dropped
        elif dropped:
            missed += 1
            out(f"  player {player}, frame {wait.frame}: \"{answer.cause}\", but the relay dropped its packet")
    good = good and right == blamed
    out(f"relay check: {right} of {blamed} waits put down to a lost packet hung on a packet the relay dropped; "
        f"{missed} other waits hung on a dropped packet")
    return good


def percentile(values, percent):
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(len(ordered) * percent / 100))]


def report(match, least, from_frame, drops, out=print):
    answers = []
    for player, log in sorted(match.logs.items()):
        seconds = (log.frames[-1].time - log.frames[0].time) / 1000000 if len(log.frames) > 1 else 0
        out(f"player {player}: {len(log.frames)} frames in {seconds:.0f} s, {len(log.waits)} waits, "
            f"{sum(wait.length for wait in log.waits) / 1000:.0f} ms in all")
        if log.flushes:
            out(f"  writing the record: {len(log.flushes)} times, {statistics.mean(log.flushes) / 1000:.2f} ms on average, "
                f"{max(log.flushes) / 1000:.2f} ms at most")
        for wait in log.waits:
            if wait.length >= least * 1000 and wait.frame >= from_frame:
                answers.append((player, wait, match.explain(player, wait)))

    for (sender, receiver), link in sorted(match.links.items()):
        copies = sum(len(times) for key, times in link.sent.items() if key[0] != ACK)
        lost = sum(link_losses(link).values())
        line = f"player {sender} to {receiver}: {len(link.data)} packets, {copies - len(link.data)} resent, {lost} copies lost"
        if link.trips:
            late = [trip - link.usual(time) for time, trip in zip(link.clean_times, link.trips)]
            line += f"; against the usual trip, 95% within {percentile(late, 95) / 1000:.0f} ms and 99% within {percentile(late, 99) / 1000:.0f} ms"
        out(line)

    for player, log in sorted(match.logs.items()):
        slow = collections.defaultdict(list)
        starved = 0
        for frame in log.parts:
            entry = log.slow_frame(frame)
            if frame >= from_frame and entry:
                slow[entry.part].append((entry.work, frame))
                starved += entry.processor < entry.work / 2
        if slow:
            out(f"\nslow frames of player {player}, by the part that took the most time ({starved} had the processor for under half of their work):")
            for part, entries in sorted(slow.items(), key=lambda item: -sum(entry[0] for entry in item[1])):
                worst = max(entries)
                out(f"  {part}: {len(entries)} frames, longest {worst[0]:.0f} ms at frame {worst[1]}")

    out(f"\nwaits of {least:g} ms or more from frame {from_frame}: {len(answers)}")
    totals = collections.defaultdict(list)
    for player, wait, answer in answers:
        totals[answer.cause].append(wait.length / 1000)
        through = f" (through player {answer.through})" if answer.through is not None else ""
        out(f"  player {player}, frame {wait.frame}: {wait.length / 1000:.0f} ms, {answer.cause}{through}: {answer.detail}")
    if answers:
        out("\nby cause:")
        for cause in CAUSES:
            if totals[cause]:
                out(f"  {cause}: {len(totals[cause])} waits, {sum(totals[cause]):.0f} ms in all, longest {max(totals[cause]):.0f} ms")

    good = True
    if drops:
        out("")
        good = check_drops(match, answers, drops, out)
    return answers, good


def self_test():
    failures = []

    def check(what, condition):
        print(("ok      " if condition else "FAILED  ") + what)
        if not condition:
            failures.append(what)

    def pair(build, clock_offset=0):
        """Two players that send one packet every 50 ms over a 40 ms link, changed by build before they are read."""
        logs = [Log(0, 7, 0), Log(1, 7, 0)]
        for step in range(200):
            for me in (0, 1):
                time = step * 50000 + (clock_offset if me else 0)
                for part in range(3):
                    logs[me].add(time + part * 16667, FRAME, NOBODY, NOBODY, 0, 9, step * 3 + part, 3 << 16 | 60)
                logs[me].add(time + 10, SEND, 1 - me, NOBODY, DATA_NOACK, step, step * 3, 30)
                logs[1 - me].add(step * 50000 + 40010 + (0 if me else clock_offset), RECEIVE, me, NOBODY, DATA_NOACK, step, step * 3, 1000)
        build(logs)
        return Match(logs)

    def only_answer(match, player=0):
        return match.explain(player, match.logs[player].waits[-1])

    # Player 0 waits on frame 308 for player 1's frame 300, packet 100, which is due at 5,040,010.
    def lost_frame(logs):
        del logs[0].read[1][DATA_NOACK, 100]
        logs[0].add(5050000, WAIT, 1, NOBODY, 0, 40010, 308, 16000)

    def late_frame(logs):
        logs[0].read[1][DATA_NOACK, 100] = [(5085000, 1000)]
        logs[0].add(5045000, WAIT, 1, NOBODY, 0, 40000, 308, 1000)

    def unread_frame(logs):
        logs[0].read[1][DATA_NOACK, 100] = [(5085000, 44000)]
        logs[0].add(5045000, WAIT, 1, NOBODY, 0, 40000, 308, 1000)

    def move_player_one(logs, step, delay):
        frames = logs[1].frames
        for place, mark in enumerate(frames):
            if mark.frame >= step * 3:
                frames[place] = mark._replace(time=mark.time + delay)
        for (code, number), times in logs[1].sent[0].items():
            if number >= step:
                times[0] += delay
                logs[0].read[1][code, number] = [(when + delay, gap) for when, gap in logs[0].read[1][code, number]]

    def one_slow_frame(logs):
        move_player_one(logs, 100, 200000)
        logs[0].add(5133000, WAIT, 1, NOBODY, 0, 107010, 308, 1000)

    def behind(logs):
        logs[0].add(5010000, WAIT, 1, NOBODY, 0, 30010, 308, 1000)

    def slow_draw(logs):
        logs[0].add(5039000, WAIT, 1, NOBODY, 0, 40000, 308, 39000)

    def lost_order(logs):
        logs[1].add(5000020, SEND, 0, NOBODY, DATA_ACK, 0, 300, 60)
        logs[1].add(5150020, SEND, 0, NOBODY, DATA_ACK, 0, 303, 60)
        logs[0].add(5190020, RECEIVE, 1, NOBODY, DATA_ACK, 0, 311, 1000)
        logs[0].add(5133000, WAIT, NOBODY, 1, 0, 57020, 308, 1000)

    def second_hand(logs):
        # Player 1 waits for a packet of player 0 that was lost, so player 1's next packet is late.
        del logs[1].read[0][DATA_NOACK, 97]
        logs[1].add(4860000, WAIT, 0, NOBODY, 0, 80010, 299, 1000)
        move_player_one(logs, 100, 80000)
        logs[0].add(5060000, WAIT, 1, NOBODY, 0, 60010, 308, 1000)

    for offset in (0, 9000000000):
        note = " with clocks hours apart" if offset else ""
        check("a frame packet that never arrives is a lost packet" + note, only_answer(pair(lost_frame, offset)).cause == "lost packet")
        check("a packet later than its neighbours is a late packet" + note, only_answer(pair(late_frame, offset)).cause == "late packet")
        check("one long frame of the sender is a slow frame" + note, only_answer(pair(one_slow_frame, offset)).cause == "slow frame")
    answer = only_answer(pair(one_slow_frame))
    check("the slow frame is named", "frame 299" in answer.detail)
    check("a packet left unread is a late read", only_answer(pair(unread_frame)).cause == "late read")
    check("a sender on time but behind is a close pace", only_answer(pair(behind)).cause == "close pace")
    check("a wait that outlasts its packet is a slow redraw", only_answer(pair(slow_draw)).cause == "slow redraw")
    answer = only_answer(pair(lost_order))
    check("an order packet that needed its second copy is a lost packet", answer.cause == "lost packet" and "sent 2 times" in answer.detail)
    answer = only_answer(pair(second_hand))
    check("a wait for a waiting player takes that wait's cause", answer.cause == "lost packet" and answer.through == 1)

    alone = pair(lost_frame).logs[0]
    check("one file shows a lost frame packet", Match([alone]).explain(0, alone.waits[-1]).cause == "lost packet")
    alone = pair(one_slow_frame).logs[0]
    check("one file cannot tell a slow player", Match([alone]).explain(0, alone.waits[-1]).cause == "unknown")

    log = Log(0, 7, 0)
    names = [("logic", None, 0, False), ("objects", 0, 0, False), ("pathfind", 0, 0, True), ("queue", None, 0, False), ("wait", None, 0, False),
             ("total", None, 1, False), ("total", None, 2, False), ("frame", None, 0, False), ("netwait", None, 0, False), ("cpu", None, 0, False)]
    for part, (name, parent, group, shared) in enumerate(names):
        number, frame, value = struct.unpack("<IiI", name.encode().ljust(12, b"\0"))
        log.add(0, PART_NAME, group | (0x80 if shared else 0), NOBODY if parent is None else parent, part, number, frame, value)

    def slow(at, **took):
        for name, value in took.items():
            log.add(0, PART, NOBODY, NOBODY, {"draw": 5, "present": 6}.get(name, next((n for n, entry in enumerate(names) if entry[0] == name), 0)),
                    0, at, value * 1000)
        return log.slow_frame(at)

    entry = slow(10, frame=100, logic=60, objects=50, pathfind=40, queue=35, netwait=30, wait=2, cpu=70)
    check("a slow frame goes down to its largest part", entry.part == "logic > objects > with pathfind" and entry.took == 50 and entry.work == 70)
    entry = slow(11, frame=90, logic=5, draw=80, present=75, cpu=10)
    check("a present counts as part of the draw", entry.part == "draw > present")
    entry = slow(12, frame=300, logic=5, draw=6, cpu=12)
    check("time in no part is untimed", entry.part == "untimed" and entry.took == 289)

    match = pair(lost_frame)
    check("the loss is counted once", link_losses(match.links[1, 0]) == {(DATA_NOACK, 100): 1} and not link_losses(match.links[0, 1]))

    print("SELF-TEST PASSED" if not failures else f"SELF-TEST FAILED: {len(failures)} check(s)")
    return 0 if not failures else 1


def main(argv):
    if "--self-test" in argv:
        return self_test()

    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+", metavar="PACKETS.BIN")
    parser.add_argument("--least", type=float, default=16.0, help="shortest wait listed, in milliseconds")
    parser.add_argument("--from-frame", type=int, default=60, help="first frame looked at; the start of a match is uneven")
    parser.add_argument("--drops", help="the list of dropped packets that a test relay wrote")
    options = parser.parse_args(argv)
    try:
        match = Match([read_log(path) for path in options.logs])
        _, good = report(match, options.least, options.from_frame, options.drops)
    except (OSError, ValueError) as error:
        print(f"packet_waits: {error}")
        return 1
    return 0 if good else 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
