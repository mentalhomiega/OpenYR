"""Lists the ticked Phobos keys that no test names.

A key counts as named when a file under tests/ holds it as a whole word, so this finds keys that nothing tries. It cannot
tell whether a test that names a key also proves it.

Run from the repository root: python docs/research/tools/untested_keys.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
ROW = re.compile(r"^\| ✔ `([^`]+)` \| ([^|]*)\|")


def main():
    texts = []
    for path in (ROOT / "tests").rglob("*"):
        if path.is_file() and path.suffix.lower() in {".txt", ".ini", ".map", ".mpr", ".cpp", ".h", ".py"}:
            texts.append(path.read_bytes().decode("latin-1"))
    words = set(re.findall(r"[A-Za-z0-9_.<>-]+", "\n".join(texts)))
    section = ""
    found = {}
    for line in (ROOT / "docs/research/phobos-tags.md").read_text(encoding="utf-8").splitlines():
        if line.startswith("## "):
            section = line[3:]
        match = ROW.match(line)
        if match and match.group(1) not in words and not re.search(r"[ <*]", match.group(1)):
            found.setdefault(section, []).append(f"{match.group(1)} ({match.group(2).strip()})")
    for section, keys in found.items():
        print(f"{section}: {len(keys)}")
        for key in keys:
            print(f"  {key}")


if __name__ == "__main__":
    main()
