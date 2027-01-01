---
title: Set garrison and bunker bonuses for each structure
category: feature
release: 0.2.0
targets:
- type: key
  id: OccupyDamageMultiplier
  scope: buildingtype
  effect: added
- type: key
  id: OccupyROFMultiplier
  scope: buildingtype
  effect: added
- type: key
  id: BunkerDamageMultiplier
  scope: buildingtype
  effect: added
- type: key
  id: BunkerROFMultMultiplier
  effect: added
- type: key
  id: BunkerWallsUpSound
  scope: buildingtype
  effect: added
- type: key
  id: BunkerWallsDownSound
  scope: buildingtype
  effect: added
- type: key
  id: BunkerStateUpdateDelay
  scope: buildingtype
  effect: added
- type: key
  id: BunkerStateUpdateDelay
  scope: global-rules
  effect: added
- type: key
  id: BunkerableAnyway
  effect: added
credit: [MentalHomiega]
---

Garrisoned structures and tank bunkers in `rulesmd.ini` can have their own multipliers, sounds and closing speed. `BunkerableAnyway=yes` lets a vehicle without a turret into a bunker.
