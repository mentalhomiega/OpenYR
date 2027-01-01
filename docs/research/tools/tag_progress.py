#!/usr/bin/env python3
"""Rank the Ares or Phobos tags that mods use by whether this engine reads them.

Usage: python tag_progress.py [--origin ares] [--code DIR] [--tick TABLE] MOD_FOLDER...

A tag counts as read when a string literal in the engine source (code/*.cpp,
code/*.h) names it, exactly, through a printf-style pattern such as
"Versus.%s", or as a literal prefix such as "Missile." joined to a second
literal such as "Damage". This finds tags the engine asks the INI for; it cannot tell
whether the behaviour behind a read tag is complete.

Three kinds of row cannot be found that way and have sources of their own:

- "Trigger action 501 (...)", "Trigger event 600 (...)" and "Script action 10000"
  count when the lists of code/mapnumbers.h say that the number RUNS. The engine
  checks at compile time that each such number has a function.
- A behaviour without a key counts when data/<origin>-places.txt gives the file
  and a text of the code that does it, and the file still holds that text. The
  same file can say that a row is not complete although the source names its key.
- A key listed in docs/research/<origin>-not-needed.md, which gives the reason
  for each, counts as done.

Each tag name in data/<origin>.txt is one row: a name with <x> stands for the
whole family of keys it matches. Use counts are key occurrences in each mod.

--tick TABLE adds the tick (✔) to rows of a tag table such as ares-tags.md
whose first cell is one of the names and which the source reads, and prints
the ticked rows whose tag the source does not name, for checking by hand.
"""
import argparse
import re
import sys
from pathlib import Path

import mod_scan

TOOLS = Path(__file__).resolve().parent
DEFAULT_CODE = TOOLS.parents[2] / "code"
LITERAL = re.compile(r"'(?:[^'\\\n]|\\.)*'|\"((?:[^\"\\\n]|\\.)*)\"")
FORMAT = re.compile(r"%[-+ 0-9.]*[sdiux]")
PREFIX = re.compile(r"^[a-z][a-z0-9]*\.$")
NUMBER_ROW = re.compile(r"^(Trigger action|Trigger event|Script action) (\d+)(?: \(.*\))?$")
NUMBER_LISTS = {"Trigger action": "PhobosActions", "Trigger event": "PhobosEvents", "Script action": "PhobosScriptLines"}
NOT_NEEDED_ROW = re.compile(r"^\| `([^`]*)`")
TICK = "✔"
UNFINISHED = "unfinished"


def code_strings(code_dir):
    """Return the lower-case string literals of the engine source."""
    found = set()
    for pattern in ("*.cpp", "*.h"):
        for path in code_dir.rglob(pattern):
            text = path.read_text(encoding="latin-1")
            for match in LITERAL.finditer(text):
                literal = match.group(1)
                if literal and 2 <= len(literal) <= 80:
                    found.add(literal.lower())
    return found


def format_patterns(strings):
    """Compile the printf-style literals that could build a key name."""
    patterns = []
    for literal in strings:
        if "%" not in literal or " " in literal:
            continue
        if len(FORMAT.sub("", literal)) < 4:
            continue
        pieces = FORMAT.split(literal)
        patterns.append(re.compile("^" + ".+".join(re.escape(p) for p in pieces) + "$"))
    return patterns


def running_numbers(code_dir):
    """Return the ranges that code/mapnumbers.h marks as running, by the name of their list."""
    path = code_dir / "mapnumbers.h"
    ranges = {}
    if path.exists():
        current = None
        for line in path.read_text(encoding="latin-1").splitlines():
            start = re.search(r"RangeType (\w+)\[\]", line)
            if start:
                current = ranges.setdefault(start.group(1), [])
            entry = re.match(r"\s*\{(\d+), (\d+), RUNS,", line)
            if entry and current is not None:
                current.append((int(entry.group(1)), int(entry.group(2))))
    return ranges


def load_places(path):
    """Return {row name: (file, text)} of a places file; the file of a row that is not complete is "unfinished"."""
    places = {}
    if path.exists():
        for line in path.read_text(encoding="utf-8").splitlines():
            if line.strip() and not line.startswith("#"):
                name, file, text = line.split("\t", 2)
                places[name] = (file, text)
    return places


def load_not_needed(path):
    """Return the lower-case keys of the first column of a not-needed table."""
    if not path.exists():
        return set()
    matches = (NOT_NEEDED_ROW.match(line) for line in path.read_text(encoding="utf-8").splitlines())
    return {match.group(1).lower() for match in matches if match}


class Reader:
    """Answers whether the engine source names a key."""

    def __init__(self, code_dir, places=None, not_needed=()):
        self.code_dir = code_dir
        self.numbers = running_numbers(code_dir)
        self.places = places or {}
        self.not_needed = not_needed
        self.strings = code_strings(code_dir)
        self.patterns = format_patterns(self.strings)
        # Literals such as "Missile." that a reader joins to a second literal to build each key of a family.
        self.prefixes = [s for s in self.strings if PREFIX.match(s)]

    def reads(self, key):
        low = key.lower()
        variants = {low, re.sub(r"\d+$", "", low), re.sub(r"\(\w+\)$", "", low), re.sub(r"\(n\)", "0", low)}
        if variants & self.strings:
            return True
        for prefix in self.prefixes:
            if any(v.startswith(prefix) and v[len(prefix):] in self.strings for v in variants):
                return True
        return any(p.match(v) for p in self.patterns for v in variants)

    def reads_name(self, name):
        """A family name such as Versus.<x> counts with a sample member."""
        if name.lower() in self.not_needed:
            return True
        if name in self.places:
            file, text = self.places[name]
            path = self.code_dir.parent / file
            return file != UNFINISHED and path.exists() and text in path.read_text(encoding="latin-1")
        number = NUMBER_ROW.match(name)
        if number:
            value = int(number.group(2))
            return any(first <= value <= last for first, last in self.numbers.get(NUMBER_LISTS[number.group(1)], ()))
        return self.reads(re.sub(r"<[^>]*>", "sample", name))


def load_tag_names(origin):
    names = []
    for line in (TOOLS / "data" / (origin + ".txt")).read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line and not line.startswith("#") and line not in names:
            names.append(line)
    return names


def name_matcher(name):
    if "<" not in name:
        low = name.lower()
        return lambda key: key == low or re.sub(r"\d+$", "", key) == low or re.sub(r"\(\w+\)$", "", key) == low
    pieces = re.split(r"<[^>]*>", name.lower())
    regex = re.compile("^" + ".+".join(re.escape(p) for p in pieces) + "$")
    return lambda key: bool(regex.match(key))


def mod_uses(folder):
    """Return {lower-case key: occurrences} for one mod folder."""
    entries, _ = mod_scan.scan_folder(folder)
    uses = {}
    for _, key in entries:
        if not key.isdigit():
            low = key.lower()
            uses[low] = uses.get(low, 0) + 1
    return uses


def progress(names, mods, reader):
    """Return rows (name, [uses per mod], read) for every tag name."""
    rows = []
    for name in names:
        match = name_matcher(name)
        counts = [sum(n for key, n in uses.items() if match(key)) for uses in mods]
        rows.append((name, counts, reader.reads_name(name)))
    return rows


def tick_table(table, names, reader):
    """Tick rows of a tag table that the source reads; return unread ticked rows."""
    known = {name.lower() for name in names}
    lines = table.read_text(encoding="utf-8").splitlines(keepends=True)
    doubtful = []
    row = re.compile(r"^\| (" + TICK + r" )?`([^`]*)` \| ([^|]*) \|")
    for number, line in enumerate(lines):
        match = row.match(line)
        if not match:
            continue
        name = match.group(2)
        if name.lower() not in known and name not in reader.places and name.lower() not in reader.not_needed and not NUMBER_ROW.match(name):
            continue
        # A places line "name (section or type)" speaks for one of several rows with the name.
        exact = f"{name} ({match.group(3)})"
        read = reader.reads_name(exact if exact in reader.places else name)
        if read and not match.group(1):
            lines[number] = "| " + TICK + " " + line[2:]
        elif match.group(1) and not read:
            doubtful.append(name)
    table.write_text("".join(lines), encoding="utf-8")
    return doubtful


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("mods", type=Path, nargs="+")
    parser.add_argument("--origin", default="ares", choices=("ares", "phobos"))
    parser.add_argument("--code", type=Path, default=DEFAULT_CODE)
    parser.add_argument("--tick", type=Path, help="tag table to tick")
    args = parser.parse_args(argv)
    reader = Reader(args.code, load_places(TOOLS / "data" / (args.origin + "-places.txt")),
                    load_not_needed(TOOLS.parent / (args.origin + "-not-needed.md")))
    names = load_tag_names(args.origin)
    mods = [mod_uses(folder) for folder in args.mods]
    rows = progress(names, mods, reader)
    used = [r for r in rows if any(r[1])]
    print("tags used by the mods: %d, read: %d (%.1f%%)" % (
        len(used), sum(r[2] for r in used), 100.0 * sum(r[2] for r in used) / max(1, len(used))))
    print("all tags: %d, read: %d (%.1f%%)" % (
        len(rows), sum(r[2] for r in rows), 100.0 * sum(r[2] for r in rows) / max(1, len(rows))))
    for name, counts, read in sorted(used, key=lambda r: (-max(r[1]), r[0].lower())):
        if not read:
            print("unread used: %s %s" % (name, " ".join(str(c) for c in counts)))
    for name, counts, read in sorted(rows, key=lambda r: r[0].lower()):
        if not read and not any(counts):
            print("unread unused: %s" % name)
    if args.tick:
        for name in tick_table(args.tick, names, reader):
            print("ticked but not named in the source: %s" % name)
        row_lines = [line for line in args.tick.read_text(encoding="utf-8").splitlines() if re.match(r"^\| (" + TICK + r" )?`", line)]
        print("rows of %s: %d, ticked: %d" % (args.tick.name, len(row_lines), sum(line.startswith("| " + TICK) for line in row_lines)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
