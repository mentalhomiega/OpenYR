---
format_id: theme-ini
title: THEMEMD.INI
summary: Registers music track IDs and each track's playlist settings.
kind: file
filenames:
  - THEMEMD.INI
key_scopes:
  - file: theme01.ini
    section:
      kind: identifier
      source: theme
  - file: theme01.ini
    section:
      kind: literal
      name: General
related:
  - { type: format, id: aud }
  - { type: format, id: opents-ini }
source_files:
  - code/init.cpp
  - code/theme.cpp
  - code/themeini.cpp
---

The game reads `THEMEMD.INI` once at startup and builds the track list from it. When the file cannot be read, the game shows an initialization error and closes. [OPENTS.INI](/formats/opents-ini/#the-files-it-reads) can change the file name, and its `ThemeExpansion` key can name a second file that is read over the first.

`[Themes]` values register track IDs. Each ID names the track's section and, unless the section sets [`Sound=`](/keys/sound/), the base name of its music file. The text to the left of the `=` is only a label, and the list keeps the order the entries are read in. An ID listed twice appears once, at its first position. [Music](/systems/music/) explains how that order and each track's settings decide what plays.

The `[General]` section holds the settings that apply to every track: the fade and crossfade times, and the music level under an ion storm's sound.

```ini title="THEMEMD.INI"
[Themes]
0=MYTHEME

[MYTHEME]
Name=Example theme
Length=3.27
Normal=yes
```

A second file named by `ThemeExpansion` is combined with the first as if they were one file. A key that both files set, in the same section, takes the value from the second file. A track section present in both takes each key from the second file when that file sets it, and from the first otherwise.

Give the `[Themes]` entries in the second file labels that the first does not use. A reused label replaces the earlier entry with that label. The new ID is placed among the second file's entries in the order that file lists them, and the replaced ID is no longer a track unless another label lists it.
