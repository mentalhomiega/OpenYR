---
title: Show ore on the radar when its animation has no art
category: fix
release: 0.2.0
targets:
- type: key
  id: CellAnim
  effect: changed
credit: [MentalHomiega]
---

A map or mod that gave ore a `CellAnim=` without artwork crashed the game as soon as the radar drew a cell of it. Such ore now has the color of ordinary ore on the radar.
