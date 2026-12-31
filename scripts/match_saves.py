#!/usr/bin/env python3
"""Plays saved and loaded matches with two or more copies of the game on this computer.

Each case of tests/savedmatches/<name>.ini seats people and computer players, plays one or more launches and says what must
come out. Every copy listens on 127.0.0.1 only and runs hidden and muted. After each load the copies must agree on the check
value, the random draws and the money of every house in every frame, and each must report the same seats.

    python -I scripts/match_saves.py --game <OpenYRGame.exe> --data <game data folder> [--only <regex>] [--mods <folder>]

The case file, read with configparser:

[match]         map, ai (computer players), settings (lines for [Settings], one per line), mod, sections (raw launch file text),
                lobby (yes for a match set up in the LAN lobby: the first person hosts and starts it when the others have accepted),
                options (lines for the player's settings file)
[seats]         <name> = side, color[, watch]        one line per person; the first is the host
[launch 1..n]   seconds, load (a save file to resume), seats (the names that take part, all by default),
                colors (name=color, ...), sides (name=side, ...), plays (a watcher who takes a player's seat), settings, sections, frames (frames that every segment must
                share), expect (text each log must hold), refuse (yes when every copy must refuse the launch),
                pause (name=frame ms: the copy stands still there), desync (yes when the match goes out of sync on purpose),
                grows (the countries that must own more buildings at the last "houses" step than at the first),
                leaves (the names that leave the match before the load), again (the last frame up to which the loaded game must repeat what was played before it was loaded)
[script <name>] the autotest steps of that person in the first launch; [script <name> <launch>] in a later one;
                [script *] and [script * <launch>] for everybody. A line "<frame> load [place]" in one for everybody has the host
                load a save of the match (matchload) and the others wait for it. The lines after it, and those after a line
                "load" in a person's own script, run in the loaded game
"""

import argparse
import configparser
import os
import pathlib
import re
import socket
import subprocess
import sys
import time

SETTINGS = """[Intro]
Play=no

[Options]
GameSpeed=0
MenuStyle=Modern
ReportUpload=never

[Video]
ScreenWidth=640
ScreenHeight=480
Fullscreen=no
StretchMovies=no
RenderFrameRate=0
WindowWidth=0
WindowHeight=0

[Audio]
SoundVolume=0.000000
VoiceVolume=0.000000
ScoreVolume=0.000000
InGameMusic=no
"""

LAN_ROOM = """ui waitfor backdrop 120
ui waitbutton Multiplayer 60
ui press Multiplayer
ui waitbutton Local network (LAN) 60
ui press Local network (LAN)
ui waitfor new 60
ui set handle {name}
ui wait 500
"""

LAN_HOST = """ui click new
ui waitfor swatch0 60
ui wait 60000
ui text #seats
ui click go
ui wait 3000"""

LAN_GUEST = """ui waittext {host}'s Game 240
ui wait 500
ui choose {host}'s Game
ui wait 800
ui press Join
ui waitfor accept 60
ui wait 5000
{watch}ui press Accept
ui wait 3000"""

LAN_WATCH = """ui click side0
ui wait 600
ui choose side0|Spectator
ui wait 1500
"""

FRAME_LINE = re.compile(r'(SYNC|SYNC_DRAWS|HOUSE_SYNC) frame (\d+) (.*)')
HASH_LINE = re.compile(r'AUTOTEST hash frame (\d+) (.*)')
SEAT_LINE = re.compile(r'AUTOTEST   (seat|house|counts) (.*)')
LOAD_LINE = re.compile(r'LOADING GAME \[[^\]]*\] - Complete')

# The frames each person's copy played last in the case, for a later launch that plays some of them again.
PLAYED = {}


def lines_of(text):
    return [line.strip() for line in (text or '').splitlines() if line.strip()]


def pairs_of(text):
    return dict((part.split('=')[0].strip(), part.split('=')[1].strip()) for part in (text or '').split(',') if '=' in part)


def free_ports(count):
    sockets = [socket.socket(socket.AF_INET, socket.SOCK_DGRAM) for _ in range(count)]
    try:
        for each in sockets:
            each.bind(('127.0.0.1', 0))
        return [each.getsockname()[1] for each in sockets]
    finally:
        for each in sockets:
            each.close()


class Case:
    def __init__(self, path):
        self.name = path.stem
        self.ini = configparser.ConfigParser(interpolation=None, delimiters=('=',), comment_prefixes=(';',), strict=True)
        self.ini.optionxform = str
        # A script's lines hold no '=' of their own, so they are read as text and not as keys.
        self.scripts = {}
        plain, script = [], None
        for line in path.read_text(encoding='utf-8').splitlines():
            head = re.match(r'\[(.+)\]\s*$', line)
            if head:
                script = head[1][7:] if head[1].startswith('script ') else None
                if script is not None:
                    self.scripts[script] = []
                    continue
            if script is None:
                plain.append(line)
            elif line.strip() and not line.startswith(';'):
                self.scripts[script].append(line)
        self.ini.read_string('\n'.join(plain))
        self.match = self.ini['match']
        self.seats = {name: [part.strip() for part in value.split(',')] for name, value in self.ini['seats'].items()}
        self.launches = [self.ini[section] for section in self.ini.sections() if section.startswith('launch')]

    def script(self, name, launch, is_host):
        """The steps of one person: the own ones and those for everybody, in the order of their frames between two loads."""
        suffix = '' if launch == 0 else f' {launch + 1}'
        own, shared, loads = [[]], [[]], []
        for line in self.scripts.get(name + suffix, []):
            if line.strip() == 'load':
                own.append([])
            else:
                own[-1].append(line)
        for line in self.scripts.get('*' + suffix, []):
            words = line.split()
            if words[1] == 'load':
                # The host may be a few frames ahead when it asks, so the others wait from a little earlier.
                loads.append(f"{words[0]} matchload {words[2] if len(words) > 2 else ''}" if is_host else f'{int(words[0]) - 60} matchload wait')
                shared.append([])
            else:
                shared[-1].append(line)
        steps = []
        for index in range(max(len(own), len(shared))):
            part = with_frames(own[index] if index < len(own) else []) + with_frames(shared[index] if index < len(shared) else [])
            steps += [line for _, line in sorted(part, key=lambda pair: pair[0])]
            steps += loads[index:index + 1]
        return steps


def frame_of(line):
    """The frame of a script line, or -1 for a menu step."""
    return int(line.split()[0]) if line[0].isdigit() else -1


def with_frames(lines):
    """Each line with its frame; a menu step belongs to the frame of the line before it."""
    pairs, frame = [], -1
    for line in lines:
        frame = max(frame, frame_of(line))
        pairs.append((frame, line))
    return pairs


def room_steps(case, name, names):
    host = name == names[0]
    watch = LAN_WATCH if 'watch' in case.seats[name] else ''
    return (LAN_ROOM + (LAN_HOST if host else LAN_GUEST)).format(name=name, host=names[0], watch=watch).splitlines()


def launch_file(case, launch, name, names, ports):
    colors, sides = pairs_of(launch.get('colors')), pairs_of(launch.get('sides'))

    def seat(who):
        values = case.seats[who]
        lines = [f'Name={who}', f'Side={sides.get(who, values[0])}', f'Color={colors.get(who, values[1])}', f'Port={ports[who]}']
        return lines + (['IsSpectator=True'] if 'watch' in values[2:] and who not in launch.get('plays', '') else [])

    settings = lines_of(case.match.get('settings')) + lines_of(launch.get('settings'))
    if launch.get('load'):
        settings += ['LoadSaveGame=yes', f"SaveGameName={launch['load']}"]
    entries = [f"Scenario={case.match['map']}", *seat(name), f"Host={'yes' if name == names[0] else 'no'}",
            'BindAddress=127.0.0.1', f"AIPlayers={case.match.get('ai', '0')}", 'Credits=10000', 'UnitCount=0', 'GameSpeed=0',
            'Seed=1', 'ShortGame=no', *settings]
    # An entry of the case replaces the one above it.
    text = ['[Settings]', *(f'{key}={value}' for key, value in dict(entry.split('=', 1) for entry in entries).items())]
    for number, other in enumerate((who for who in names if who != name), 1):
        text += ['', f'[Other{number}]', *seat(other), 'Ip=127.0.0.1']
    return '\n'.join(text + [''] + lines_of(case.match.get('sections')) + lines_of(launch.get('sections'))) + '\n'


def segments_of(log):
    """The frames of the log, split at each load: {frame: {kind: [text]}}, and the seat lines."""
    segments = [({}, [])]
    for line in log.splitlines():
        if LOAD_LINE.search(line):
            segments.append(({}, []))
        elif found := FRAME_LINE.search(line):
            segments[-1][0].setdefault(int(found[2]), {}).setdefault(found[1], []).append(found[3])
        elif found := HASH_LINE.search(line):
            # The step writes its first line twice when its frame is one it repeats on.
            segments[-1][0].setdefault(int(found[1]), {})['hash'] = [found[2]]
        elif found := SEAT_LINE.search(line):
            # Whose copy wrote the line is not part of what the copies share.
            segments[-1][1].append(found[1] + ' ' + found[2])
    played = [segment for segment in segments if segment[0]]
    for frames, _ in played:
        # The first line of a part counts the draws since the line before it, from before the load.
        frames[min(frames)].pop('SYNC_DRAWS', None)
    return played


def play(case, number, launch, options, work):
    names = [part.strip() for part in launch['seats'].split(',')] if 'seats' in launch else list(case.seats)
    ports = dict(zip(names, free_ports(len(names))))
    pauses = {who: value for who, value in re.findall(r'(\w+)=([\d ]+)', launch.get('pause', ''))}
    debug = pathlib.Path(options.game).parent / 'Debug'
    processes, markers = {}, {}
    began = time.time()
    for name in names:
        user = work / name
        (user / 'Saved Games').mkdir(parents=True, exist_ok=True)
        lobby = case.match.getboolean('lobby', False)
        # The room is laid out for a larger frame than the launched matches need.
        settings = SETTINGS.replace('=640', '=1280').replace('=480', '=720') if lobby else SETTINGS
        (user / 'RA2MD.INI').write_text('\n'.join([settings, *lines_of(case.match.get('options'))]) + '\n', encoding='ascii')
        (user / 'SPAWN.INI').write_text(launch_file(case, launch, name, names, ports), encoding='ascii')
        markers[name] = f'MATCHSAVES {case.name} {number + 1} {name} {int(began)}'
        steps = (room_steps(case, name, names) if lobby else []) + [f'0 log {markers[name]}'] + case.script(name, number, name == names[0])
        if name in pauses:
            frame, ms = pauses[name].split()
            place = next((index for index, line in enumerate(steps) if frame_of(line) > int(frame)), len(steps))
            steps.insert(place, f'{frame} stall {ms}')
        script = user / 'steps.txt'
        script.write_text('\n'.join(steps) + '\n', encoding='ascii')
        command = [str(options.game), f'-DATADIR={options.data}', f'-USERDIR={user}', *([] if lobby else ['-SPAWN']), '-WIN', '-MULTIINSTANCE',
                   f'-AUTOTEST={script}', '-SYNCLOG', '-AUTOTEST-UNCAPPED']
        if case.match.get('mod'):
            command.append('-MOD=' + case.match['mod'])
        processes[name] = subprocess.Popen(command, cwd=pathlib.Path(options.game).parent,
                                           env={**os.environ, 'OPENYR_LAN_MEET': '1'} if lobby else None)
    deadline = began + int(launch.get('seconds', '90'))
    while time.time() < deadline and any(process.poll() is None for process in processes.values()):
        time.sleep(0.5)
    ended = {}
    for name, process in processes.items():
        ended[name] = 'time ran out' if process.poll() is None else f'exit {process.returncode}'
        if process.poll() is None:
            process.kill()
            process.wait()

    # A crash ends a copy with a code of its own.
    faults = [] if launch.getboolean('refuse', False) else [f'{name}: {text}' for name, text in ended.items() if text not in ('exit 0', 'time ran out')]
    logs, unnamed = {}, []
    for path in debug.glob('DEBUG_*.LOG'):
        if path.stat().st_mtime < began - 5:
            continue
        text = path.read_text(encoding='latin1')
        for name in names:
            if markers[name] in text:
                logs[name] = text
        if not any(marker in text for marker in markers.values()):
            unnamed.append(text)
    refuse = launch.getboolean('refuse', False)
    if refuse:
        # A refused copy ends before its script begins.
        logs = {path.name: path.read_text(encoding='latin1') for path in debug.glob('DEBUG_*.LOG') if path.stat().st_mtime >= began}
        logs = {name: text for name, text in logs.items() if str(work) in text or case.name in text or 'Refusing to launch' in text}
    for name, text in logs.items():
        (work / f'{number + 1}-{name}.log').write_text(text, encoding='latin1')

    if refuse:
        refused = sum('Refusing to launch' in text for text in logs.values())
        if refused < len(names):
            faults.append(f'{refused} of {len(names)} copies refused')
        return faults, f'{refused} copies refused'
    leavers = [part.strip() for part in launch.get('leaves', '').split(',')]
    for name in names:
        if name not in logs:
            faults.append(f'{name}: no log, {ended[name]}')
            faults += sorted({line.strip() for text in unnamed for line in text.splitlines() if 'Refusing to launch' in line})
            continue
        for bad in ('Refusing to launch', 'EXCEPTION', '***** FAILED', 'failed; leaving the match', 'AUTOTEST refused', 'DIFFERS') \
                + (() if launch.getboolean('desync', False) else ('has gone out of sync',)):
            for line in [line for line in logs[name].splitlines() if bad in line][:2]:
                faults.append(f'{name}: {line.strip()}')
        for text in lines_of(launch.get('expect')) if name not in leavers else []:
            if not re.search(text, logs[name]):
                faults.append(f'{name}: the log does not hold "{text}"')
    if len(logs) < 1:
        return faults, 'no logs'

    parts = {name: segments_of(text) for name, text in logs.items()}
    first = next(name for name in parts if name not in launch.get('leaves', ''))
    summary = []
    for name in list(parts):
        if name in leavers:
            del parts[name]
        elif len(parts[name]) != len(parts[first]):
            faults.append(f'{name} has {len(parts[name])} parts and {first} {len(parts[first])}')
    shortest = min(len(part) for part in parts.values())
    for index in range(shortest):
        frames = set.intersection(*(set(part[index][0]) for part in parts.values()))
        summary.append(f'{min(frames)}-{max(frames)}' if frames else 'none')
        least = lines_of(launch.get('frames', '300').replace(',', '\n'))
        least = int(least[min(index, len(least) - 1)])
        if len(frames) < least and not (launch.getboolean('desync', False) and index == 0):
            faults.append(f'part {index + 1} shares {len(frames)} frames, not {least}')
        for name in parts:
            for frame in sorted(frames):
                ours, theirs = parts[first][index][0][frame], parts[name][index][0][frame]
                other = [kind for kind in ours if kind in theirs and ours[kind] != theirs[kind]]
                if other and not (launch.getboolean('desync', False) and index == 0):
                    faults.append(f'part {index + 1}: {first} and {name} differ from frame {frame} in {", ".join(other)}')
                    break
            again = int(launch.get('again', '0'))
            earlier = [part for part, _ in parts[name][:index]] + ([PLAYED[case.name, name]] if index == 0 and (case.name, name) in PLAYED else [])
            for before in earlier[-1:]:
                shared = [frame for frame in sorted(parts[name][index][0]) if frame <= again and frame in before]
                changed = next(((frame, kind) for frame in shared for kind in ('SYNC', 'HOUSE_SYNC', 'hash')
                                if kind in before[frame] and kind in parts[name][index][0][frame]
                                and before[frame][kind] != parts[name][index][0][frame][kind]), None)
                if changed:
                    faults.append(f'part {index + 1}: {name} plays on otherwise than before the load from frame {changed[0]} in {changed[1]}')
                elif again and len(shared) < 100:
                    faults.append(f'part {index + 1}: {name} repeats {len(shared)} frames only')
            seats = [parts[first][index][1], parts[name][index][1]]
            if seats[0] and seats[1] and seats[0] != seats[1]:
                differing = [line for pair in zip(*seats) if pair[0] != pair[1] for line in pair]
                faults.append(f'part {index + 1}: {first} and {name} report other seats: {differing[:2]}')
    for country in lines_of(launch.get('grows', '').replace(',', '\n')):
        counts = [int(found[1]) for line in parts[first][-1][1] if (found := re.match(rf'counts {country} buildings (\d+)', line))]
        if not counts or counts[-1] <= counts[0]:
            faults.append(f'{country} built nothing: {counts} buildings')
    stalls = sum(text.count('HANG: main thread stuck') for text in logs.values())
    if stalls:
        summary.append(f'{stalls} hang reports')
    for name in parts:
        PLAYED[case.name, name] = parts[name][-1][0]
    return faults, 'frames ' + ', '.join(summary) + '; ' + ', '.join(f'{name} {ended[name]}' for name in names)


def main():
    here = pathlib.Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--game', required=True, type=pathlib.Path)
    parser.add_argument('--data', required=True, type=pathlib.Path)
    parser.add_argument('--work', type=pathlib.Path, help='holds the user folders and the logs; matchsaves beside the game by default')
    parser.add_argument('--cases', type=pathlib.Path, default=here / 'tests' / 'savedmatches')
    parser.add_argument('--only', default='')
    options = parser.parse_args()
    options.game, options.data = options.game.resolve(), options.data.resolve()
    base = (options.work or options.game.parent / 'matchsaves').resolve()
    failed = 0
    for path in sorted(options.cases.glob('*.ini')):
        if not re.search(options.only, path.stem):
            continue
        case = Case(path)
        if case.match.get('needs') and not (options.data / case.match['needs']).exists():
            print(f'{case.name}: skipped, {case.match["needs"]} is not here', flush=True)
            continue
        work = base / case.name
        for old in list(work.glob('*/Saved Games/*')) + list(work.glob('*.log')):
            old.unlink()
        for number, launch in enumerate(case.launches):
            faults, summary = play(case, number, launch, options, work)
            print(f'{case.name} launch {number + 1}: {"FAILED" if faults else "passed"}; {summary}', flush=True)
            for fault in faults:
                print(f'    {fault}', flush=True)
            failed += bool(faults)
            if faults:
                break
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
