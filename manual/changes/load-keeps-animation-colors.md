---
title: Keep the colors of animations across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

An animation that is drawn in a player's color or in a palette of its own, such as a parachute, a destroyed building or the working parts of a structure, had wrong colors after a load. Those of a structure were right again after a frame, and the others stayed wrong until they ended.
