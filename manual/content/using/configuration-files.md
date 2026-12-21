---
title: Configuration files
summary: OpenYR reads player options, hotkeys, rules, art, media registries, and scenario data from separate files.
category: configuration
source_files:
  - code/init.cpp
  - code/options.cpp
  - code/sun.h
related:
  - type: using
    id: game-data
---

Look up a configuration fact in the area that covers it:

| Area | Covers |
| --- | --- |
| [INI Reference](/reference/) | Accepted keys, sections, value types, and established omission behavior |
| [Formats](/formats/) | File loading, registration sections, record structure, and companion files |
| [Commands](/commands/) | Hotkey command names and fixed controls |
| [Command line options](/using/command-line/) | Options accepted on the OpenYR command line |
| [Mapping](/mapping/) | Scenario sections, triggers, TeamTypes, TaskForces, Scripts, and AI triggers |

The game reads its configuration from these files:

- `RA2MD.INI` stores the player's options.
- [`KEYBOARDMD.INI`](/formats/keyboard-ini/) assigns keys to command names.
- [`UIMD.INI`](/formats/ui-ini/) sets how order lines and the sighting laser are drawn, among other interface settings. A mod can ship its own.
- Rules, art, sound, theme, and scenario files supply game and mod data.

A deployment can rename these files in [`OPENTS.INI`](/formats/opents-ini/#the-files-it-reads): the settings file, the keyboard file, `UIMD.INI`, the tutorial file, the EVA, mission and map selection files, and the rules, language rules, multiplayer rules, art, AI, sound, theme, and campaign list files together with their expansion copies. Scenario files cannot be renamed.

The game looks for each file in the [search order](/formats/opents-ini/#the-order-files-are-searched-for-in) and uses the first copy it finds. Settings and hotkeys the player saves are written to the first directory in that order, so the saved copy is read ahead of a shipped one.
