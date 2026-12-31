"""Search the texts that players, testers and modders read for wording we do not use.

Only the lines added since the last release are checked, so older texts do not have to be allowed one by one:

    PYTHONUTF8=1 python scripts/check_texts.py --since beta37.5

Exit code 0 without a finding, 1 with one, 2 when git fails. A sound finding is entered in ALLOWED with its reason.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

RECORDS = "manual/changes/"
PLAYER_DOCS = ("README.md", "docs/TESTERS.md", "docs/BUILD_HISTORY.md", "docs/SETTINGS.md")
PATHS = ["manual/changes", "manual/content", "ui", "docs", "README.md", "code/ui", "code/cncnet", "code/optionsettings.cpp",
    "code/hudelements.cpp", "code/hudlayout.cpp", "code/keybindings.cpp", "code/replayfile.cpp"]

# A part of the path, a part of the line, and why it stands.
ALLOWED = [
    ("docs/BUILD_HISTORY.md", "Go!", "the label of the Start button in earlier builds"),
    ("docs/BUILD_HISTORY.md", "You Are Victorious!", "the text of a picture of the original"),
    ("docs/research/", "\u2714", "the marks of a table of support"),
    ("manual/content/formats/ui-ini.md", "Grey", "the name of a color as the lobby shows it"),
]

EVERYWHERE = [
    ("stock phrase", re.compile(r"\b(seamless\w*|effortless\w*|robust\w*|leverag\w*|ensur\w*|crucial\w*|delv\w*|vibrant|blazing\w*"
        r"|state-of-the-art|cutting-edge|game-chang\w*|out of the box|under the hood|whether you are|whether you're)\b", re.I)),
    ("not just X but Y", re.compile(r"\bnot (just|only|merely|simply)\b[^.]{1,80}\bbut\b", re.I)),
    ("Your X, now Y", re.compile(r"\bYour \w+(?: \w+){0,3}(?:, now\b| can now\b| now\b)")),
    ("emoji", re.compile("[\U0001F300-\U0001FAFF\u2600-\u27BF]")),
]
PLAYER_TEXT = [
    ("exclamation mark", re.compile(r"[A-Za-z]!(?=[\s\"'<]|$)")),
    ("British spelling", re.compile(r"\b(colou?rblind\w*|colour\w*|grey\w*|centre[ds]?|centring|behaviour\w*|armour\w*|favourite\w*|neighbour\w*"
        r"|harbour\w*|defences?|paralys(?:ed|es|ing)|recognis\w*|cancell(?:ed|ing))\b", re.I)),
    ("several semicolons", re.compile(r"^[^|;]*;[^.;|]*;[^.;|]*\.")),
]
RECORD_TEXT = [("you in a change record", re.compile(r"\b(you|your|yours)\b", re.I))]

LABEL_WORDS = 3
MARKUP_LABEL = re.compile(r"<(?:button|label|option)\b[^>]*>([^<{]+)<|class=\"caption\">([^<{]+)<")
CODE_LABEL = re.compile(r"\.Label = \"([^\"]+)\"")
MARKUP_TEXT = re.compile(r">([^<>]+)<|\b(?:tip|desc|title|placeholder)=\"([^\"]*)\"|'([^']*)'")
CODE_TEXT = re.compile(r"\"((?:[^\"\\]|\\.)*)\"")
NOT_SHOWN = re.compile(r"DebugString|AUTOTEST|assert|^\s*(?://|#include)")


def added_lines(since):
    """Each line added since the revision, the uncommitted ones included, as (path, number, text)."""
    command = ["git", "-C", str(ROOT), "diff", "--unified=0", "--no-color", "--no-ext-diff", since, "--", *PATHS]
    output = subprocess.run(command, capture_output=True, encoding="utf-8", errors="replace", check=True).stdout
    path, number = "", 0
    for line in output.splitlines():
        if line.startswith("+++ "):
            path = line[6:].strip()
        elif line.startswith("@@"):
            number = int(re.search(r"\+(\d+)", line).group(1))
        elif line.startswith("+"):
            yield path, number, line[1:].rstrip()
            number += 1


def shown_texts(path, line):
    """The parts of a line that a reader sees."""
    if path.endswith(".rml"):
        return [text for match in MARKUP_TEXT.findall(line) for text in match if " " in text or text.isalpha()]
    if path.endswith((".cpp", ".h")):
        return [] if NOT_SHOWN.search(line) else [text for text in CODE_TEXT.findall(line) if " " in text]
    if path.endswith(".md"):
        return [re.sub(r"`[^`]*`|\]\([^)]*\)", " ", line)]
    return []


def labels(path, line):
    if path.endswith(".rml"):
        return [first or second for first, second in MARKUP_LABEL.findall(line)]
    return CODE_LABEL.findall(line) if path.endswith(".cpp") else []


def findings_of(path, line):
    rules = list(EVERYWHERE)
    if not path.startswith("docs/") or path in PLAYER_DOCS:
        rules += PLAYER_TEXT
    if path.startswith(RECORDS):
        rules += RECORD_TEXT
    for text in shown_texts(path, line):
        for name, pattern in rules:
            match = pattern.search(text)
            if match:
                yield name, match.group(0)
    for label in labels(path, line):
        if len(label.split()) > LABEL_WORDS:
            yield "long label", label
        if re.search(r"\w's\b|s'(?:\s|$)", label):
            yield "possessive label", label


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--since", required=True, help="tag or revision of the last release")
    since = parser.parse_args().since
    count = 0
    try:
        for path, number, line in added_lines(since):
            if any(part in path and text in line for part, text, _ in ALLOWED):
                continue
            for name, found in findings_of(path, line):
                print(f"{path}:{number}: {name}: {found}")
                count += 1
    except subprocess.CalledProcessError as error:
        print(error.stderr, file=sys.stderr)
        return 2
    print(f"{count} findings in the texts added since {since}")
    return 1 if count else 0


if __name__ == "__main__":
    sys.exit(main())
