---
title: Hide cloaked enemies and enemy pips in games started from the menus
category: fix
release: 0.2.0
targets:
- type: system
  id: observers
  effect: changed
credit: [MentalHomiega]
---

The battle behind the menus is watched as an observer, and a mission or match started over it kept the observer's view. Cloaked enemies showed as shadows without a detector, enemy units showed their pips and healing marks under the mouse pointer, and the radar worked without a radar structure. Loading a save made in such a game corrects it.
