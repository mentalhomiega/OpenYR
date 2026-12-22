---
title: Keep debris drawn from a unit's model safe when a map changes the unit
category: fix
release: 0.2.0
targets:
- type: key
  id: ShareSource
  effect: changed
credit: [MentalHomiega]
---

Debris that borrows a vehicle's voxel model with `ShareSource=` drew freed memory, and could crash the game, once a map or a later rules file changed the vehicle's section. A map that changed only the debris deleted the vehicle's own model. The debris now takes the model the vehicle has when it is drawn. Debris without a readable `.VXL` of its own is no longer drawn, where it crashed the game.
