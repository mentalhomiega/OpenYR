---
title: The mission list shows a star for the difficulty each mission was won on
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

When the Mission progress setting is on, a won mission in the modern mission list has a star before its name: bronze for the first difficulty, silver for the second and gold for the third. The difficulty's name stands at the end of the row, and the details say "Won on Hard", with the name the difficulty list gives the level, so a mod's own names are used. A mission won on a harder difficulty keeps that level when it is won again on an easier one. `MissionProgress.ini` in the user folder keeps the level in a `[Difficulty]` section beside the `[Won]` list, which stays as it was; a file from an earlier build still loads, and its missions have an outlined star and read "Won". The level is the one the mission was played at, so a mission loaded from a save counts at the difficulty it was saved on. A file the game cannot read is kept as `MissionProgress.ini.damaged` and the record starts again.
