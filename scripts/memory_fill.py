#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
"""Finds values the game reads or saves before it sets them, by playing one match twice.

    python -I scripts/memory_fill.py --bin <build>/bin/Release --work <folder> [--only REGEX] [--slots 2] [--repeat] [--keep]

Each scene is played unattended with fresh memory filled with 00 and again with CD
(OPENYR_MEMORY_FILL, code/memfill.h). The state hashes of every fourth frame and the state a save
would hold, dumped at a few frames, must be the same. A value that differs is listed with its
class and the source line that saves it, at the first of those frames. --repeat plays CD twice
instead, which shows what differs without any difference in the fill.

The scenes run through scripts/run_autotest.ps1 of the workspace that holds this worktree. The
build is copied into the work folder, once for each game that plays at the same time.

Exit codes: 0 no difference, 3 a difference, 1 a run failed.
"""

import argparse
import collections
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

WORKSPACE = Path(__file__).resolve().parents[2]

# Units of every kind, and every stock superweapon, on the ground both sides have on XMP08T2 (52,56 is its middle).
FORCES = """10 grantunit MTNK 40 60
10 grantunit HTNK 42 60
10 grantunit APOC 44 60
10 grantunit SREF 46 60
10 grantunit MGTK 48 60
10 grantunit V3 50 60
10 grantunit FV 40 63
10 grantunit HTK 42 63
10 grantunit CMIN 44 63
10 grantunit TNKD 46 63
10 grantunit MIND 48 63
10 grantunit ROBO 50 63
10 grantunit E1 40 66
10 grantunit GGI 42 66
10 grantunit SHK 44 66
10 grantunit IVAN 46 66
10 grantunit JUMPJET 48 66
10 grantunit CLEG 50 66
10 grantunit YURI 52 66
10 grantunit TERROR 54 66
10 grantunit DOG 56 66
10 grantunit TANY 58 66
10 grantunit HIND 40 70
10 grantunit ZEP 44 70
10 grantunit ORCA 48 70
10 grantunit BEAG 50 70
10 grantunit DISK 52 70
10 houseunit MTNK@#1 60 50
10 houseunit APOC@#1 62 50
10 houseunit MIND@#1 64 50
10 houseunit E2@#1 60 53
10 houseunit SHK@#1 62 53
10 houseunit FLAKT@#1 64 53
10 houseunit VIRUS@#1 66 53
10 houseunit BRUTE@#1 68 53
10 houseunit DEST@#1 52 50
10 houseunit SUB@#1 54 50
10 houseunit CARRIER@#1 56 50
10 houseunit DRED@#1 52 53
10 houseunit AEGIS@#1 54 53
10 houseunit SQD@#1 56 53
200 move MTNK 60 52
200 move HTNK 60 52
200 move SREF 60 52
200 strike ORCA 60 50
200 strike BEAG 62 50
200 strike ZEP 62 50
"""
SUPERS = "".join(
    f"{frame} grant {name}\n{frame + 3} fire {name} {x} {y}\n"
    for frame, name, x, y in (
        (300, "NukeSpecial", 62, 50), (500, "LightningStormSpecial", 62, 52), (900, "IronCurtainSpecial", 42, 60),
        (1000, "ForceShieldSpecial", 42, 60), (1100, "PsychicDominatorSpecial", 62, 52),
        (1500, "GeneticConverterSpecial", 62, 53), (1600, "ParaDropSpecial", 60, 56),
        (1700, "AmericanParaDropSpecial", 46, 62), (1800, "SpyPlaneSpecial", 60, 50),
        (1900, "ChronoSphereSpecial", 44, 60), (1950, "ChronoWarpSpecial", 56, 60),
        (2000, "PsychicRevealSpecial", 70, 40)))

Scene = collections.namedtuple("Scene", "steps frames arguments")
# The checksums of the log, each as (what it covers, value): the hash and the types' rules, which players of a match compare.
CHECKSUMS = {
    "state hashes": re.compile(r"AUTOTEST hash frame (\d+) (.*)"),
    "object checksums": re.compile(r"AUTOTEST statecrc frame (\d+) (.*)"),
    "type checksums": re.compile(r"AUTOTEST typecrc (\S+) (\S+)"),
}
# The power bar's pips move by the system clock, so they differ between any two runs. They do not reach the game's rules.
CLOCK_FILES = ("power.cpp",)
SKIRMISH = ["-AIPlayers", "3", "-AICountries", "5,1,9"]
RICH = "[Settings]\nCredits=300000\nSuperWeapons=yes\nCrates=yes"
SCENES = {
    "stock-forces": Scene(FORCES + SUPERS, (1, 60, 700, 2100, 5000), ["-Map", "XMP08T2.MAP", *SKIRMISH, "-Settings", RICH]),
    "stock-advanced": Scene("", (1, 1200, 9000), ["-Map", "XMP29U2.MAP", *SKIRMISH[:2], "-AICountries", "9,5,0", "-Settings", RICH + "\nComputerAI=Advanced"]),
    "stock-snow": Scene("", (1, 6000), ["-Map", "XMP03T4.MAP", *SKIRMISH, "-Settings", RICH]),
    "stock-campaign": Scene("", (1, 600, 4000), ["-Map", "ALL01UMD.MAP", "-Campaign"]),
    "stock-campaign-soviet": Scene("", (1, 600, 4000), ["-Map", "SOV04DMD.MAP", "-Campaign"]),
    "mo-forces": Scene(FORCES + SUPERS, (1, 60, 700, 2100, 5000), ["-Mods", "MentalOmega", "-Map", "XMP08T2.MAP", *SKIRMISH, "-Settings", RICH]),
    "mo-advanced": Scene("", (1, 9000), ["-Mods", "MentalOmega", "-Map", "XMP29U2.MAP", *SKIRMISH, "-Settings", RICH + "\nComputerAI=Advanced"]),
    "mo-campaign": Scene("", (1, 600, 4000), ["-Mods", "MentalOmega", "-Map", "EMIGDAL.MAP", "-Campaign"]),
    "mo-campaign-allied": Scene("", (1, 600, 4000), ["-Mods", "MentalOmega", "-Map", "AHAMARTIA.MAP", "-Campaign"]),
}


def play(scene, fill, tag, folder, copies):
    """Plays the scene with the fill and returns its log text."""
    spec = SCENES[scene]
    dumps = "".join(f"{frame} statedump {folder / f'{tag}-{frame}.dmp'}\n" for frame in spec.frames)
    script = folder / f"{tag}.txt"
    script.write_text(f"1 hash 4\n1 statecrc 100\n1 typecrc\n{spec.steps}{dumps}{spec.frames[-1] + 1} quit\n", encoding="ascii")
    copy = copies.pop()
    try:
        run = subprocess.run(
            ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(WORKSPACE / "scripts/run_autotest.ps1"),
             "-BinDir", str(copy), "-Script", str(script), "-Seconds", "900", "-Uncapped", *spec.arguments,
             "-Filter", "AUTOTEST|Exception|exited|stopped"],
            env={**os.environ, "OPENYR_MEMORY_FILL": fill}, stdin=subprocess.DEVNULL, capture_output=True, text=True,
            encoding="utf-8", errors="replace", check=False)
    finally:
        copies.append(copy)
    log = run.stdout + run.stderr
    (folder / f"{tag}.log").write_text(log, encoding="utf-8")
    return log


def read_marks(path):
    """The (offset, name) lines of an index or a trace file."""
    with open(path, encoding="utf-8", errors="replace") as lines:
        return [(int(offset), name) for offset, _, name in (line.rstrip("\n").partition(" ") for line in lines)]


def records(marks, size):
    """{(name, place among the records of that name): (start, end)}"""
    count = collections.Counter()
    found = {}
    for index, (start, name) in enumerate(marks):
        end = marks[index + 1][0] if index + 1 < len(marks) else size
        found[name, count[name]] = (start, end)
        count[name] += 1
    return found


def values(marks, content, start, end):
    """The traced values of one record as (source line, bytes)."""
    at = bisect_marks(marks, start)
    out = []
    while at < len(marks) and marks[at][0] < end:
        stop = marks[at + 1][0] if at + 1 < len(marks) else len(content)
        out.append((marks[at][1], content[marks[at][0]:min(stop, end)]))
        at += 1
    return out


def bisect_marks(marks, offset):
    low, high = 0, len(marks)
    while low < high:
        middle = (low + high) // 2
        if marks[middle][0] < offset:
            low = middle + 1
        else:
            high = middle
    return low


def compare_dumps(first, second):
    """{class and source line: how many of its values differ, and the first}"""
    a, b = first.read_bytes(), second.read_bytes()
    if a == b:
        return {}
    marks_a, marks_b = read_marks(f"{first}.idx"), read_marks(f"{second}.idx")
    trace_a, trace_b = read_marks(f"{first}.trc"), read_marks(f"{second}.trc")
    all_a, all_b = records(marks_a, len(a)), records(marks_b, len(b))
    seen = collections.OrderedDict()

    def note(key, example):
        if key not in seen:
            seen[key] = [0, example]
        seen[key][0] += 1

    for record in all_a.keys() | all_b.keys():
        if record not in all_a or record not in all_b:
            note((record[0], "(the record is in one dump only)"), f"#{record[1]}")
            continue
        if a[slice(*all_a[record])] == b[slice(*all_b[record])]:
            continue
        for one, other in zip(values(trace_a, a, *all_a[record]), values(trace_b, b, *all_b[record])):
            if one != other and not re.search(r"(?:^|[\\/])(?:" + "|".join(CLOCK_FILES) + r"):", one[0]):
                note((record[0], one[0]), f"#{record[1]} {one[1][:16].hex(' ')} | {other[1][:16].hex(' ')}")
                if one[0] != other[0] or len(one[1]) != len(other[1]):
                    break
    return {f"{name.removeprefix('class ')} {re.split(r'[/' + chr(92) * 2 + ']', line)[-1]}": f"{count} differ, first {example}"
            for (name, line), (count, example) in sorted(seen.items())}


def compare_checksums(first, second):
    """How many frames both logs hash, whether a checksum differs, and lines that say so."""
    lines = []
    frames = 0
    for kind, pattern in CHECKSUMS.items():
        a, b = dict(pattern.findall(first)), dict(pattern.findall(second))
        shared = [key for key in a if key in b]
        wrong = [key for key in shared if a[key] != b[key]]
        frames = frames or len(shared)
        lines.append(f"{len(shared)} {kind}: " + (f"{len(wrong)} differ, first {wrong[0]}" if wrong else "all the same"))
    return frames, any("differ" in line for line in lines), lines


def check(scene, options, copies):
    folder = options.work / scene
    folder.mkdir(parents=True, exist_ok=True)
    for dump in folder.glob("*.dmp*"):
        dump.unlink()
    fills = ("CD", "CD") if options.repeat else ("00", "CD")
    logs = [play(scene, fill, tag, folder, copies) for fill, tag in zip(fills, "ab")]
    lines = []
    failed = False
    for fill, log in zip(fills, logs):
        if "exited with 0" not in log:
            failed = True
            lines.append(f"fill {fill}: " + (re.search(r"^(?:exited|stopped after).*", log, re.M) or ["no game ran"])[0])
    count, differs, found = compare_checksums(*logs)
    failed = failed or count == 0
    lines += found
    listed = set()
    for frame in SCENES[scene].frames:
        first, second = folder / f"a-{frame}.dmp", folder / f"b-{frame}.dmp"
        if not first.exists() or not second.exists():
            lines.append(f"frame {frame}: no dump")
            failed = True
            continue
        found = compare_dumps(first, second)
        differs = differs or bool(found)
        lines.append(f"frame {frame}: " + ("same state" if not found else f"{len(found)} values differ"))
        lines += [f"  {place}: {detail}" for place, detail in found.items() if place not in listed]
        listed.update(found)
    if not options.keep:
        for dump in folder.glob("*.dmp*"):
            dump.unlink()
    return failed, differs, f"== {scene}: {'FAILED' if failed else 'DIFFERS' if differs else 'same'}\n" + "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--bin", type=Path, required=True, help="the build's bin/Release folder")
    parser.add_argument("--work", type=Path, required=True, help="a folder for the copies, logs and dumps")
    parser.add_argument("--only", default="", help="play only the scenes whose name matches")
    parser.add_argument("--slots", type=int, default=2, help="games at the same time")
    parser.add_argument("--repeat", action="store_true", help="use the same fill twice")
    parser.add_argument("--keep", action="store_true", help="keep the dumps")
    options = parser.parse_args()
    options.work = options.work.resolve()

    copies = []
    for slot in range(options.slots):
        copy = options.work / f"bin-{slot}"
        shutil.copytree(options.bin, copy, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("user", "Debug", "Exceptions", "*.map", "OpenYRTest.exe"))
        copies.append(copy)

    names = [name for name in SCENES if re.search(options.only, name)]
    failed = differs = False
    with concurrent.futures.ThreadPoolExecutor(options.slots) as pool:
        for wrong, other, report in pool.map(lambda name: check(name, options, copies), names):
            failed, differs = failed or wrong, differs or other
            print(report, flush=True)
    return 1 if failed else 3 if differs else 0


if __name__ == "__main__":
    sys.exit(main())
