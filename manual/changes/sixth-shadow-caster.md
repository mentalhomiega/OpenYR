---
title: Leave out a sixth shadow-casting tile set
category: fix
release: 0.2.0
targets:
- type: key
  id: ShadowCaster
  effect: changed
credit: [MentalHomiega]
---

A theater file with more than five tile sets marked `ShadowCaster=yes` overwrote other data of the game as the theater loaded. The sets after the fifth cast no shadow now, and the debug log names them.
