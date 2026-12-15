#!/usr/bin/env python3
"""Writes the [Files.<Id>] section of tools/launcher/content.ini: the names of the files that belong to a mod.

The launcher installs a mod from a folder or archive by copying only the files this list matches, so the player's
own game folder (other mission packs, saves, client files) never ends up in Mods\\<Folder>.

Usage:
    py scripts/gen_mod_files.py --mod MentalOmega --source game/Mods/MentalOmega --extra "expandmo*.mix"
    py scripts/gen_mod_files.py --mod GedoEdition --source game/Mods/GedoEdition

The official download is also played from a CnCNet-client folder, where the mod's files sit beside the game's own
and the client's. Name that folder with --client to take names from it as well:
    --folder INI             every file below INI\\ (a folder only the mod owns), written as the pattern INI\\*
    --names Resources        the files below Resources\\ by name, minus --skip-ext, --skip-dir and --skip-name entries
    --root "thememo.mix"        the files of the client folder's top level that match (a pattern, listed by name)

Mental Omega 3.3.6 as shipped (the CnCNet client folder is game (mental omega)):
    py scripts/gen_mod_files.py --mod MentalOmega --source game/Mods/MentalOmega --extra "expandmo*.mix" --extra THEMEMO.MIX --extra RA2MO.ini --extra "MapsMO\\*.map" --client "game (mental omega)" --folder INI --names Resources --skip-ext .exe --skip-ext .dll --skip-ext .dylib --skip-ext .so --skip-ext .1 --skip-ext .0 --skip-ext .xnb --skip-ext .txt --skip-dir Binaries --skip-dir XNABinaries --skip-name "*ddraw*" --skip-name "dxwnd*" --skip-name "aqrit*" --skip-name "qres*" --root "expandmo*.mix" --root "mapsmo*.mix" --root "movmo*.mix" --root "multimo.mix" --root "thememo.mix" --root "ra2mo.ini"

The list is every file below the source folder (names only, nothing is copied), plus the loose INI names the
mod's own mod.ini [Files] section points at, plus each --extra pattern. mod.ini and backups are left out (the
installer always keeps mod.ini). Run it again whenever a new official mod version is the reference.
"""
import argparse
import configparser
import fnmatch
import pathlib
import re


def collect(source, extra):
    names = {}
    for path in sorted(source.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(source).as_posix().replace("/", "\\")
        low = relative.lower()
        if low == "mod.ini" or ".bak" in low:
            continue
        names[low] = relative
    mod_ini = source / "mod.ini"
    if mod_ini.is_file():
        parser = configparser.ConfigParser(interpolation=None)
        parser.optionxform = str
        parser.read(mod_ini, encoding="utf-8-sig")
        if parser.has_section("Files"):
            for key, value in parser.items("Files"):
                if key.lower() != "theatersuffix" and value:
                    names.setdefault(value.lower(), value)
        if parser.has_section("Archives"):
            for key, value in parser.items("Archives"):
                if key.lower() == "theme" and value:
                    names.setdefault(value.lower(), value)
    for pattern in extra:
        names.setdefault(pattern.lower(), pattern)
    return sorted(names.values(), key=str.lower)


def client_names(client, args):
    """Names from a CnCNet-client folder: whole-folder patterns, folders listed by name, and root files."""
    names = {}
    skip_ext = {e.lower() for e in args.skip_ext}
    skip_dir = {d.lower() for d in args.skip_dir}
    for folder in args.folder:
        names[folder.lower() + "\\*"] = folder + "\\*"
    for folder in args.names:
        for path in sorted((client / folder).rglob("*")):
            if not path.is_file():
                continue
            relative = path.relative_to(client).as_posix().split("/")
            leaf = relative[-1]
            if any(part.lower() in skip_dir for part in relative[1:-1]) or pathlib.Path(leaf).suffix.lower() in skip_ext:
                continue
            if any(fnmatch.fnmatch(leaf.lower(), pattern.lower()) for pattern in args.skip_name):
                continue
            joined = "\\".join(relative)
            names[joined.lower()] = joined
    for pattern in args.root:
        for path in sorted(client.glob("*")):
            if path.is_file() and fnmatch.fnmatch(path.name.lower(), pattern.lower()):
                names[path.name.lower()] = path.name
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--content", default="tools/launcher/content.ini")
    parser.add_argument("--mod", required=True, help="the mod's Id, as in [Mod.<Id>]")
    parser.add_argument("--source", required=True, help="the official mod folder to list")
    parser.add_argument("--extra", action="append", default=[], help="a pattern to add (may repeat)")
    parser.add_argument("--client", help="a CnCNet-client folder of the mod to take names from as well")
    parser.add_argument("--folder", action="append", default=[], help="a folder of --client only the mod owns (becomes <folder>\\*)")
    parser.add_argument("--names", action="append", default=[], help="a folder of --client to list by name")
    parser.add_argument("--root", action="append", default=[], help="a pattern for files at the top level of --client")
    parser.add_argument("--skip-ext", action="append", default=[], help="an extension to leave out of --names folders, with the dot")
    parser.add_argument("--skip-dir", action="append", default=[], help="a folder name to leave out of --names folders")
    parser.add_argument("--skip-name", action="append", default=[], help="a file name pattern to leave out of --names folders")
    args = parser.parse_args()

    found = {n.lower(): n for n in collect(pathlib.Path(args.source), args.extra)}
    if args.client:
        found.update(client_names(pathlib.Path(args.client), args))
    names = sorted(found.values(), key=str.lower)
    block = "[Files.%s]\n; Generated by scripts/gen_mod_files.py from the official %s files. %d entries.\n" % (args.mod, args.mod, len(names))
    block += "".join("File=%s\n" % name for name in names)

    path = pathlib.Path(args.content)
    text = path.read_text(encoding="utf-8")
    section = re.compile(r"^\[Files\.%s\]\n.*?(?=^\[|\Z)" % re.escape(args.mod), re.S | re.M)
    if section.search(text):
        text = section.sub(lambda _: block + "\n", text, count=1)
    else:
        text = text.rstrip("\n") + "\n\n" + block
    path.write_text(text, encoding="utf-8", newline="\n")
    print("%s: %d names" % (args.mod, len(names)))


if __name__ == "__main__":
    main()
