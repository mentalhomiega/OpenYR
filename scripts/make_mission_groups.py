"""Writes a mod's mission grouping file (INI/MissionGroups.ini) from the CnCNet client's mission list.

    python -I scripts/make_mission_groups.py "<client folder>/INI/BattleClient.ini" scripts/gedo_mp/MentalOmega.missiongroups.ini

Each mission of the client's [Battles] list names its faction in SideName= and its act in Act=. The groups are the factions'
acts in the order the client lists them: a mission under one of the client's special operations heading keeps that heading,
and a heading with no acts of its own (Foehn Origins, which the client files as Act=2 throughout) keeps its own name.
The file only reads the client's list; the epilogue maps, which the client does not list, are named by hand under [Epilogues]:
they have no movie, so the game plays each map as a watch-only cinematic from Movies & Credits.
"""
import re
import sys

FACTIONS = {"allies": "Allied", "soviets": "Soviet", "epsilon": "Epsilon", "foehn": "Foehn"}
DASH = "—"


def read_sections(path):
    text = open(path, "rb").read().decode("cp1252")
    sections, current = {}, None
    for line in text.splitlines():
        match = re.match(r"\s*\[(\w+)\]", line)
        if match:
            current = match.group(1)
            sections.setdefault(current, [])
        elif current and "=" in line and not line.lstrip().startswith(";"):
            key, value = line.split("=", 1)
            sections[current].append((key.strip(), value.split(";")[0].strip()))
    return sections


def main(source, target):
    sections = read_sections(source)
    lookup = {name: dict(entries) for name, entries in sections.items()}
    headings, members = [], []
    heading = None
    for _, value in sections["Battles"]:
        info = lookup.get(value)
        if info is None:
            continue
        if "Scenario" not in info:
            title = info.get("Description", "").strip("- ").strip()
            heading = title or None
            continue
        side = FACTIONS.get(info.get("SideName", "").lower(), info.get("SideName", "Other"))
        act = info.get("Act", "")
        if heading and ("special" in heading.lower() or "origins" in heading.lower()):
            group = "Special Operations" if "special" in heading.lower() else "%s %s Origins" % (side, DASH)
        else:
            group = "%s %s Act %s" % (side, DASH, act)
        if group not in headings:
            headings.append(group)
        members.append((info["Scenario"].upper(), headings.index(group) + 1))

    with open(target, "w", encoding="utf-8", newline="\n") as out:
        out.write("; Mental Omega's missions by faction and act, made by scripts/make_mission_groups.py from the client's\n")
        out.write("; INI\\BattleClient.ini (SideName= and Act= of each mission, in the client's order). The mod's mod.ini finds this\n")
        out.write("; file as INI\\MissionGroups.ini without a key; see manual/content/formats/mod-ini.md.\n\n[Groups]\n")
        for number, name in enumerate(headings, 1):
            out.write("%d=%s\n" % (number, name))
        out.write("\n; Map file = the group's number. The missions keep this order inside a group.\n[Missions]\n")
        for scenario, number in members:
            out.write("%s=%d\n" % (scenario, number))
        out.write("\n; Epilogue maps are scripted cinematics, not missions. The game leaves them out of the mission list and plays each\n")
        out.write("; one from Movies & Credits, with no controls. Nothing before the | means no movie, so the map itself plays; the text\n")
        out.write("; after it is the name the Movies list shows. The client does not list these maps.\n[Epilogues]\n")
        for scenario, title in (("ALLEND.MAP", "Allied Epilogue"), ("SOVEND.MAP", "Soviet Epilogue"),
                                ("EPSEND.MAP", "Epsilon Epilogue"), ("FOEEND.MAP", "Foehn Epilogue")):
            out.write("%s=| %s\n" % (scenario, title))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
