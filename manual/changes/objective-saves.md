---
title: Save the mission when an objective is completed
category: feature
release: 0.2.0
targets:
- type: key
  id: AutoSaveObjectives
  effect: added
- type: format
  id: save-games
  effect: changed
- type: format
  id: eva-ini
  effect: changed
credit: [MentalHomiega]
---

A campaign mission saves itself when an objective is completed, under a name such as Soviet 1 - Capture 4 Power Plants to Power Time Machine. The ten newest of these saves are kept apart from quick saves and autosaves, and Load Last Save finds them after a lost mission. Objective saves on the Game page turns them off, and a mod can mark its own announcer lines with `ObjectiveComplete=yes`.
