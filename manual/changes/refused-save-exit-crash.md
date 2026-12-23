---
title: Quit cleanly after a saved game is refused
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

When the game refused a saved game because an object it names was missing, quitting afterwards or loading another game could crash. The mission's trigger types from the refused file are now each deleted once.
