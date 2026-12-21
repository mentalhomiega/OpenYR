---
format_id: rmgmd-ini
title: RMGMD.INI
summary: Sets the random map generator's tiberium range, lighting, vegetation range and tree limit.
kind: file
filenames:
  - RMGMD.INI
key_scopes:
  - file: rmgmd.ini
    section:
      kind: literal
      name: General
related:
  - { type: system, id: map-generation }
  - { type: format, id: map-seed }
  - { type: format, id: mod-ini }
source_files:
  - code/rmgsettings.cpp
  - code/mapgen.cpp
---

`RMGMD.INI` holds the random map generator's settings, all in its `[General]` section. The generator reads the file each time it lays out a map, for a dialog preview and for a map that is played, and the map generator dialog reads it again each time its randomize button is pressed. The file is found through the ordinary file search, so a mod folder's copy takes precedence over the game's. When no copy is found, every setting keeps its default.

Every player in a multiplayer random map match needs the same file, because different settings lay out a different map from the same seed and the match goes out of sync. The settings are part of the rules checksum, so a LAN host refuses a player whose settings differ from its own, as it refuses one with different rules, and a replay recorded with other settings does not play. A match started from a launch file, such as one the CnCNet client starts, is not checked.

```ini title="RMGMD.INI"
[General]
RMGMinimumTiberium=900
RMGMaximumTiberium=1050
; morning, day, dusk, night
RMGLevelLightSettings=3,3,3,3
TemperateAmbientLight=75,100,75,35
TemperateAmbientRed=109,108,71,51
TemperateAmbientGreen=80,94,81,46
TemperateAmbientBlue=49,68,119,141
; archipelago, continent, team continent, inland, mountainous
RMGVegetationMinimums=60,60,60,60,60
RMGVegetationMaximums=100,100,100,100,100
MaxTrees=600
```

A list is whole numbers separated by commas. The lighting lists hold one entry per time of day, in the order morning, day, dusk and night, and the vegetation lists hold one entry per Yuri's Revenge map type, in the order archipelago, continent, team continent, inland and mountainous. This generator has no map types, so [`RMGVegetationMapType`](/keys/rmgvegetationmaptype/) picks which entry of the vegetation lists is used. A list with fewer entries sets only those, and the rest keep their defaults. Entries past the last time of day or map type are ignored. The default of every list is the stock file's list.

A map's lighting comes from the snow lists on a tundra or taiga map, which uses the snow theater, and from the temperate lists on the other three biomes. [Random map generation](/systems/map-generation/) explains how each setting is used.

The stock file also lists `TemperateOrePatchLamps` and `SnowOrePatchLamps`. Neither has any effect: a generated map's only lamps are the `GALITE` floodlights around the start points.
