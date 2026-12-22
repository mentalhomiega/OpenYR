# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# Describes a replay file, or compares the recordings two players made of one match.
#
#   python -I scripts/replay_compare.py one.rep [other.rep] [--launch] [--map-to FILE]
#
# With two files it names the first event and the first state hash that differ, which is where the
# players' games went apart (docs/REPLAYS.md, "Out-of-sync matches"). It needs no game and reads
# files of any build that wrote this revision. --launch prints the launch text, and --map-to writes
# the map a file holds.
#
# Exit codes: 0 the files agree or one file was described, 1 they differ, 2 a file cannot be read.
import argparse
import struct
import sys
import zlib
from pathlib import Path

REVISION = 3
FIELD_LIMIT = 16 * 1024 * 1024
MATCH_KINDS = {0: "skirmish", 1: "LAN", 2: "online"}
EXIT_EVENT = 18  # EventClass::EXIT
RESULTS = {0: "none", 1: "won", 2: "lost"}


class Cut(Exception):
    """A field runs past the end of the file."""


class Reader:
    def __init__(self, data):
        self.data = data
        self.at = 0

    def take(self, count):
        if count > FIELD_LIMIT or self.at + count > len(self.data):
            raise Cut
        part = self.data[self.at:self.at + count]
        self.at += count
        return part

    def u8(self):
        return self.take(1)[0]

    def u32(self):
        return struct.unpack("<I", self.take(4))[0]

    def i32(self):
        return struct.unpack("<i", self.take(4))[0]

    def text(self):
        return self.take(self.u32()).decode("utf-8", "replace")

    def short(self):
        value = 0
        for shift in range(0, 35, 7):
            part = self.u8()
            value |= (part & 0x7F) << shift
            if not part & 0x80:
                return value & 0xFFFFFFFF
        raise Cut

    def signed_short(self):
        raw = self.short()
        return (raw >> 1) ^ -(raw & 1)


def read_header(reader):
    head = {"kept": reader.u8() != 0, "version": reader.u32(), "commit": reader.text(), "modified": reader.u8() != 0,
            "platform": reader.text(), "map": reader.text(), "map_crc": reader.u32(), "rules_crc": reader.u32(),
            "art_crc": reader.u32(), "ai_crc": reader.u32(), "mods": reader.text(), "seed": reader.u32(),
            "speed": reader.i32(), "hash_interval": reader.u32(), "house": reader.i32(), "launch": reader.text(),
            "title": reader.text(), "recorded": reader.u32()}
    head["players"] = []
    for _ in range(min(reader.u32(), 64)):
        head["players"].append({"name": reader.text(), "computer": reader.u8() != 0, "spectator": reader.u8() != 0,
                                "house": reader.i32(), "country": reader.i32(), "color": reader.i32(), "allies": reader.u32()})
    head["match"] = MATCH_KINDS.get(reader.u8(), "unknown")
    head["file"] = reader.text()
    size = reader.u32()
    head["map_bytes"] = zlib.decompressobj().decompress(reader.take(reader.u32()), FIELD_LIMIT) if size else b""
    return head


def read_replay(path):
    data = Path(path).read_bytes()
    reader = Reader(data)
    if data[:8] != b"OYRREPLY":
        raise ValueError(f"{path} is not a replay")
    reader.at = 8
    revision = reader.u32()
    if revision != REVISION:
        raise ValueError(f"{path} has format revision {revision}, and this script reads revision {REVISION}")
    replay = {"path": path, "size": len(data), "events": [], "hashes": {}, "timings": 0, "out_of_sync": None, "end": None, "result": "none"}
    replay.update(read_header(reader))
    frame = 0
    try:
        while reader.at < len(data):
            tag = chr(reader.u8())
            passed = reader.short()
            frame = frame - passed if tag == "Z" else frame + passed
            if tag == "E":
                kind, ahead, house = reader.u8(), reader.signed_short(), reader.signed_short()
                replay["events"].append((frame, kind, frame + ahead, house, reader.take(reader.short()).hex()))
            elif tag == "H":
                replay["hashes"][frame] = (reader.u32(), reader.u32())
            elif tag == "T":
                reader.short(), reader.short(), reader.short()
                replay["timings"] += 1
            elif tag == "X":
                houses = reader.u32()
                replay["out_of_sync"] = replay["out_of_sync"] or (frame, houses)
            elif tag == "Z":
                replay["hashes"][frame] = (reader.u32(), reader.u32())
                replay["end"] = frame
                replay["result"] = RESULTS.get(reader.u8(), "none")
            else:
                raise ValueError(f"{path} is damaged at byte {reader.at}")
    except Cut:
        pass
    replay["last"] = frame
    return replay


def describe(replay):
    print(f"{replay['path']}: {replay['size']} bytes, {replay['match']} match on {replay['map']} ({replay['title']}), "
          f"build {replay['commit']} {replay['platform']}, mods {replay['mods'] or 'none'}")
    print(f"  recorded by house {replay['house']}, frames {replay['last']}"
          f"{'' if replay['end'] is not None else ' (no end record)'}, result {replay['result']}, {len(replay['events'])} events, "
          f"{len(replay['hashes'])} hashes, {replay['timings']} timing changes, map in the file {len(replay['map_bytes'])} bytes")
    for player in replay["players"]:
        kind = "computer" if player["computer"] else "spectator" if player["spectator"] else "person"
        print(f"  house {player['house']}: {player['name']} ({kind}), country {player['country']}, color {player['color']}, allies {player['allies']:08X}")
    if replay["out_of_sync"]:
        print(f"  found out of sync at frame {replay['out_of_sync'][0]}, houses {replay['out_of_sync'][1]:08X} differed from this one")


def compare(one, other):
    for field in ("commit", "platform", "map_crc", "rules_crc", "art_crc", "ai_crc", "mods", "seed", "match", "players"):
        if one[field] != other[field]:
            print(f"the matches differ before the first frame: {field} is {one[field]} and {other[field]}")
    shared = min(one["last"], other["last"])
    first_hash = next((frame for frame in sorted(one["hashes"]) if frame <= shared and frame in other["hashes"]
                       and one["hashes"][frame] != other["hashes"][frame]), None)
    # A player who left first misses the last events of the other, and only his own file has the event he left with.
    events = [[event for event in replay["events"] if event[0] <= shared and event[1] != EXIT_EVENT] for replay in (one, other)]
    first_event = next((index for index, pair in enumerate(zip(*events)) if pair[0] != pair[1]), None)
    if first_event is None and len(events[0]) != len(events[1]):
        first_event = min(len(events[0]), len(events[1]))

    if first_event is None:
        print(f"events: the same {len(events[0])} up to frame {shared}")
    else:
        for replay, part in zip((one, other), events):
            print(f"events: first difference is number {first_event}, in {replay['path']}: "
                  f"{part[first_event] if first_event < len(part) else 'none'} (frame, type, own frame, house, data)")
    if first_hash is None:
        print(f"hashes: the same up to frame {shared}")
    else:
        same = [frame for frame in sorted(one["hashes"]) if frame < first_hash and frame in other["hashes"]]
        left, right = one["hashes"][first_hash], other["hashes"][first_hash]
        words = " and ".join(name for name, index in (("state", 0), ("targets", 1)) if left[index] != right[index])
        print(f"hashes: first difference at frame {first_hash} in the {words}: {left[0]:08X}/{left[1]:08X} and "
              f"{right[0]:08X}/{right[1]:08X}; last frame that agrees {same[-1] if same else 'none'}")
    return first_hash is not None or first_event is not None


def main():
    parser = argparse.ArgumentParser(description="Describes a replay, or compares two recordings of one match.")
    parser.add_argument("replay", nargs="+")
    parser.add_argument("--launch", action="store_true", help="print the launch text")
    parser.add_argument("--map-to", help="write the map the first file holds to this file")
    options = parser.parse_args()
    if len(options.replay) > 2:
        parser.error("give one or two replays")
    try:
        replays = [read_replay(path) for path in options.replay]
    except (OSError, ValueError, Cut, zlib.error) as fault:
        print(f"a replay cannot be read: {fault or 'it ends inside its header'}")
        return 2
    for replay in replays:
        describe(replay)
        if options.launch:
            print(replay["launch"])
    if options.map_to:
        Path(options.map_to).write_bytes(replays[0]["map_bytes"])
    return 1 if len(replays) == 2 and compare(*replays) else 0


if __name__ == "__main__":
    sys.exit(main())
