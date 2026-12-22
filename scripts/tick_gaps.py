#!/usr/bin/env python3
"""Lists the longest times between two game frames of a network match, from the SYNC lines of its debug logs.

A game that holds one player up holds up every player, so a gap shows in each log. Beside each gap stand the menu,
save and page lines logged inside it.

    python -I scripts/tick_gaps.py [--least 45] [--from-frame 60] run-A.log run-B.log
"""

import argparse
import re

STAMP = re.compile(r"^\[(\d\d):(\d\d):(\d\d\.\d+)\] (.*)")
SYNC = re.compile(r"SYNC frame (\d+)")
NOTE = re.compile(r"\.rml|settings (shown|closed)|SAVING GAME|Writing |Adding event OPTIONS")


def read_gaps(path, least):
    """Returns the number of frames and each gap as (milliseconds, frame before, frame after, time, notes)."""
    frames = 0
    gaps = []
    notes = []
    before = None
    with open(path, encoding="utf-8", errors="replace") as log:
        for line in log:
            stamp = STAMP.match(line)
            if not stamp:
                if NOTE.search(line):
                    notes.append(line.strip()[:70])
                continue
            now = (int(stamp[1]) * 3600 + int(stamp[2]) * 60 + float(stamp[3])) * 1000
            sync = SYNC.match(stamp[4])
            if not sync:
                if NOTE.search(stamp[4]) and not stamp[4].startswith("GPU:"):
                    notes.append(stamp[4][:70])
                continue
            frame = int(sync[1])
            if before and now - before[0] >= least:
                gaps.append((now - before[0], before[1], frame, line[1:13], notes))
            frames += 1
            before = (now, frame)
            notes = []
    return frames, gaps


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+")
    parser.add_argument("--least", type=float, default=45.0, help="shortest gap listed, in milliseconds")
    parser.add_argument("--from-frame", type=int, default=60, help="first frame looked at; the start of a match is uneven")
    options = parser.parse_args()
    for path in options.logs:
        frames, gaps = read_gaps(path, options.least)
        gaps = [gap for gap in gaps if gap[1] >= options.from_frame]
        print(f"{path}: {frames} frames, {len(gaps)} gaps of {options.least:.0f} ms or more")
        for length, first, last, time, notes in gaps:
            print(f"  {length:5.0f} ms, frames {first} to {last}, at {time}" + (": " + "; ".join(notes) if notes else ""))


if __name__ == "__main__":
    main()
