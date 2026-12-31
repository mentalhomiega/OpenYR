---
title: Take the lobby defaults from reloaded rules
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

The Reload rules command reads the rules files again during a match, but the rooms kept offering the defaults and the highest credits of the first reading until the game was restarted. They now follow the reloaded files.
