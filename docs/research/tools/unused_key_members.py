"""Lists the keys whose value is read into a member that nothing else in code/ uses.

Such a key is read and does nothing. The match is by the member's name, so a name that two structures share hides a key.
Run from the repository root: python docs/research/tools/unused_key_members.py
"""
import re
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
READS = (
    re.compile(r"([A-Za-z_]\w*)(?:\[[^\]]*\])?\s*=\s*(?:\([^)]*\)\s*)?[\w:<>. ]*(?:Get_|Named|From_Name|Parse)\w*(?:<[^>]*>)?\([^;]*?\"([A-Za-z][\w.%<>-]*)\""),
    re.compile(r"\bRead\w*\([^;\"]*\"([A-Za-z][\w.%-]*)\"\s*,\s*[\w.\->\[\]]*?([A-Za-z_]\w*)\s*[,)]"),
    re.compile(r"visit\(\"([^\"]+)\",\s*self\.(?:\w+\.)*(\w+)\)"),
)
PLUMBING = re.compile(r"Serialize|\bcrc\b|CRC|visit\(|OptionalKeys::|\bRead\w*\(|Get_\w+\(\s*(?:ini|\w*INI|section|art|Name)|\.Get_\w+\(")


def main():
    members = defaultdict(set)
    uses = defaultdict(int)
    for path in sorted((ROOT / "code").rglob("*")):
        if path.suffix not in {".cpp", ".h"}:
            continue
        for line in path.read_bytes().decode("utf-8", "replace").splitlines():
            line = re.sub(r"//.*", "", line).strip()
            found = set()
            for pattern in READS:
                for match in pattern.finditer(line):
                    first, second = match.groups()
                    member, key = (first, second) if pattern is READS[0] else (second, first)
                    members[member].add(key)
                    found.add(member)
            if PLUMBING.search(line) or re.fullmatch(r":?\s*\w+\((?:[-+\w.:\"]*|\w+\([-+\w., ]*\))\),?", line):
                continue
            # A declaration is no use.
            declared = re.fullmatch(r"(?:static |mutable )?[\w:<>,&* ]+?[ *&](\w+)(?:\[[^\]]*\])*\s*(?:=[^;]*|\{[^}]*\})?;", line)
            for word in set(re.findall(r"[A-Za-z_]\w*", line)):
                if word not in found and not (declared and declared.group(1) == word and not line.startswith("return")):
                    uses[word] += 1
    for member, keys in sorted(members.items()):
        if uses[member] == 0:
            print(f"{member}: {', '.join(sorted(keys))}")


if __name__ == "__main__":
    main()
