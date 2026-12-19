---
title: The mission list shows the difficulty each mission was won on
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

When the Mission progress setting is on, a won mission in the modern mission list says how it was won in words at the end of its row and under its title: "Won on Hard", with the name the difficulty list gives the level, so a mod's own names are used. A mission won on a harder difficulty keeps that level when it is won again on an easier one. `MissionProgress.ini` in the user folder keeps the level in a `[Difficulty]` section beside the `[Won]` list, which stays as it was; a file from an earlier build still loads, and its missions read "Won" with no difficulty. The level is the one the mission was played at, so a mission loaded from a save counts at the difficulty it was saved on. A file the game cannot read is kept as `MissionProgress.ini.damaged` and the record starts again.
