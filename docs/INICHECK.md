# INI checker

`inicheck` reads a rules file, and optionally the art file and a theater
control file, and lists the keys the engine does not read there and the values
it cannot read in the expected form. It only reports. Neither the tool nor its
library changes how the game reads a value.

## In the game

The game checks its rules file (`rulesmd.ini`) and art file
(`artmd.ini`) each time it loads the rules at startup, and each map's own keys and rule
overrides when the map loads. It also checks each active mod's rules and art overlays and logs
their findings under the overlay's path. The files are read at once and checked on a thread of
low priority, so neither the start nor a map load waits for the check. The findings go to the debug log as `INI check:` lines: the first
200 for each file, then its totals. The check needs `inicheck-catalog.tsv` beside the
executable; the build writes it there when Python 3 with PyYAML is installed, and a release
holds it. Without the catalog the log says once for each file that it was not checked, and the
game runs as usual.

The outcome of each check is kept in `inicheck.cache` in the player's folder. A file that has
not changed since its last check gets one line with its counts; delete `inicheck.cache` to have the
findings listed again. A test run checks at once, keeps nothing and lists the findings every time.
Three `[IniCheck]` keys of `RA2MD.INI` change that for tests: `KeepInTests=yes` keeps the
outcomes, `BackgroundInTests=yes` checks on the thread, and `Catalog=<file>` names another catalog
beside the executable.

An art section is checked as the types that read it; [Art sections](#art-sections) says which.
The mods' rules overlays count as part of the rules. A section in a mod's rules
overlay is placed through the lists in the rules file, in earlier mods' overlays and in the
overlay itself. A map's type sections are placed through the rules lists in the map or the rules
file, and its house, team and task force sections through the map's `[Houses]`, `[TeamTypes]`
and `[TaskForces]` lists.
A task force section's keys 0 to 5 are its member lines (a count and a type name); the check does not report them.
A house section's base nodes `000=`, `001=` and on, below its `NodeCount=`, are not reported either; a node at or past
`NodeCount=`, or not written with three digits, is.

Stock Yuri's Revenge files still give several hundred findings in the rules and in the art,
most of them keys the engine does not read yet, so we use the lists as a to-do list for engine work.

## Running it

Write the key catalog from the manual's generated key list, then check a file:

```bash
python tools/inicheck/export_catalog.py --output inicheck-catalog.tsv
inicheck --catalog inicheck-catalog.tsv rulesmd.ini
inicheck --catalog inicheck-catalog.tsv --art artmd.ini rulesmd.ini
```

The export script needs PyYAML, which `manual/tools/requirements.txt` already
installs. The CMake build places `inicheck` under `tools-bin/` in the build
directory.

| Option | Effect |
| --- | --- |
| `--catalog <file>` | The catalog to check against. Required. |
| `--file <name>` | Which file's keys to use, as the catalog names it. The default is `rules.ini`; use it for `rulesmd.ini` too. |
| `--art <file>` | Also checks this art file. Its sections are placed through the rules file, so pass the rules file that goes with it. |
| `--theater <file>` | Also checks this theater control file. See [Theater control files](#theater-control-files). The rules file may be left out when `--art` is not used. |
| `--unchecked` | Also lists each section the checker skipped. |
| `--tsv` | Writes each finding as one tab separated line of file, line, section, type kinds, key and value in place of the sentence. The kinds are those the checker placed the section as, such as `UnitType`, and are empty for a literal section such as `[General]`. Use it to count findings by type. |

Each finding is one line naming the file, line, section, key and value. The
exit code is 0 when there are no findings, 1 when there are, and 2 when the
catalog or the file cannot be read.

## What it reports

- A key the engine does not read in that section, such as a misspelling, a key
  of another section, or a key we have not ported yet.
- A key whose spelling matches a read key only when case is ignored. The engine
  matches section and key names exactly, so `speed=` is not `Speed=`.
- A value the engine would not read as the key's form. The forms checked are
  yes/no, whole numbers, numbers, two- and three-number points, colors and
  lists of whole numbers. A yes/no value counts by its first letter, and a
  whole number may be written in hexadecimal with a leading `$` or a trailing
  `h`, as the engine reads them. A three-number point accepts fractions
  whether the engine reads it as whole numbers or not. Values that name other
  types or sounds are not checked.

## What it checks

A section is checked when the catalog names it, such as `[General]` or
`[AI]`, or when a rules list such as `[VehicleTypes]` or `[Warheads]` names it.
The difficulty sections `[Easy]`, `[Normal]` and `[Difficult]` are checked
against the difficulty keys, such as `FirePower=` and `BuildTime=`; the
export script writes them under those three names. A listed section is checked against the keys of that type kind, so a vehicle
section accepts vehicle keys and the keys every object type reads.

Weapons and projectiles are found by following the keys that name them:

| Key | Read in | Named section is checked as |
| --- | --- | --- |
| `Primary=`, `Secondary=`, `ElitePrimary=`, `EliteSecondary=`, `Weapon1=` to `Weapon18=`, `EliteWeapon1=` to `EliteWeapon18=` | an infantry, vehicle, aircraft or structure section | a weapon |
| `Projectile=` | a weapon section | a projectile |
| `Warhead=` | a weapon section | a warhead |

A key is followed only from a section of the kind that reads it, so
`Projectile=` in a vehicle section is reported and its value is not followed.
A section named both in a list and by a key is checked against the keys of
both kinds.

## Art sections

In the game and with `--art`, an art section is checked against the keys of the
types that read it. A type listed in the rules reads the art section named by its `Image=` in
the rules, or else the section of its own name. An animation reads the section
of its own name, whatever its `Image=`. A projectile reads art only when its
rules section has an `Image=`. A section that several types read accepts the
keys of all of them.

The section that an infantry type's art section names with `Sequence=` holds
that type's do-strings. It is checked against the do-string keys, which are
the names in the engine's sequence table: `Ready=`, `Guard=`, `Walk=`,
`FireUp=`, `Die1=`, `Deploy=` and the rest. Each value is a frame, a count and
a jump, written as whole numbers separated by commas, then optionally a facing
of `N`, `NE`, `E`, `SE`, `S`, `SW`, `W` or `NW`. The engine reads the numbers
in decimal only, accepts no blank before a comma and ignores a facing it does
not know without a message, so the checker reports all three. Any other key
in the sequence section is reported, including art keys such as `Crawls=`. A
`Sequence=` line is followed only from an art section that an infantry type
reads, as described above.

An art section no type reads is skipped. That includes the own-name section of
a type whose `Image=` names another section, and a sequence section that no
infantry type's art section names.

## Theater control files

`--theater` checks a theater control file, such as `temperat.ini`, in three
kinds of section:

- `[General]`, against the tile keys the engine reads there, such as
  `RampBase=` and `ClearTile=`.
- Each `[TileSet0000]`-style section, named `TileSet` and a four-digit number,
  against the tile set keys `TilesInSet=`, `LastTilesInSet=`, `SetName=`,
  `FileName=`, `Morphable=` and the others the engine reads there.
- The section that a tile set's `SetName=` names, against the per-tile keys
  `Tile01Anim=`, `Tile01XOffset=`, `Tile01YOffset=`, `Tile01AttachesTo=` and
  `Tile01ZAdjust=`.

The tile number is written with at least two digits, so `Tile1Anim=` is
reported. The engine reads these keys only from the section `SetName=` names,
so the same key in the `TileSet` section is also reported. A tile's
`Tile01XOffset=`, `Tile01YOffset=`, `Tile01AttachesTo=` and `Tile01ZAdjust=`
are read only when its `Tile01Anim=` is set.

The engine reads `TileSet0000`, `TileSet0001` and so on, and stops at the first
number whose section is missing or whose `TilesInSet=` is missing or negative.
The checker stops at the same place. The `TileSet` sections after it, and the
sections their `SetName=` names, are skipped and listed by `--unchecked`.

The checker does not compare a tile number with `TilesInSet=`, so
`Tile09Anim=` in a four-tile set is accepted although the engine never reads
it.

## Skipped sections

Every other section is skipped, such as a weapon nothing names and sections
whose names the catalog does not give, such as the land types.

## Limits

The catalog holds the keys the manual's extractor finds in the source, plus the
keys the engine builds from a number or a name, which the export script adds
from its `PATTERN_SCOPES` list: the numbered `art.ini` structure keys
`DockingOffset0=`, `DamageFireOffset0=`, `AddOccupy1=`, `RemoveOccupy1=`,
`PowerUp1Anim=` and `Foundation.0=` and up, the weapons `Weapon19=` to `Weapon127=`
with their elite and `FLH` keys, the `WeaponTurretIndex1=` to `WeaponTurretIndex127=` keys
of a vehicle, the `Insignia.<rank>` keys, the
`Versus.<armor>` keys of a warhead with their three switches, the keys of a
missile's flight settings under the prefixes `V3Rocket`, `DMisl`, `CMisl` and
`Missile.`, the numbered `Tile01Anim=` keys of a theater tile set, and the
do-string keys of an infantry sequence. It reads the do-string names from the
`SequenceName` table in `code/infatype.cpp`. A key the engine builds in code
that is not in that list is reported although the engine reads it. When a new
reader builds its key names with `snprintf` or a prefix, add its family to the
list. Treat a finding as something to look at, not as proof of an error.

## The catalog format

`export_catalog.py` writes one line per place the engine reads a key, as five
tab-separated fields: the key, the file, the section, the type kinds and the
value type. The section is the literal section name, `*` for an object
section, or `@` followed by the section source for a section that other lines
name, such as `@tile-set`. The checker leaves a section source it cannot place
unchecked. A key holding a range, such as `Weapon{1-18}` or
`DockingOffset{0-}` with an open end, stands for each key with a number in that
range written without leading zeros. A lower bound with a leading zero, as in
`Tile{01-}Anim`, stands for numbers printed with at least that many digits:
`Tile01Anim` and `Tile12Anim` match, `Tile1Anim` does not. A key holding `{*}`,
such as `Versus.{*}` or `Versus.{*}.ForceFire`, stands for each key whose
middle part is one or more characters other than a dot, such as an armor name
that the rules declare. Lines starting with
`#` are skipped. Do not edit a written catalog; export it again after
`manual/data/ini-keys.yaml` changes.

## Tests

`tests/inicheck` pins the library with a small inline catalog and needs no
game data. The `inicheck-cli` test runs the tool on the sample in
`tools/inicheck/`.
