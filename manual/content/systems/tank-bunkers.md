---
title: Tank bunkers
summary: "How a vehicle enters a bunker, fights from it with better damage, rate of fire and range, and leaves it."
category: combat-targeting
keys:
  - Bunker
  - Bunkerable
  - BunkerDamageMultiplier
  - BunkerROFMultiplier
  - BunkerWeaponRangeBonus
  - BunkerWallsUpSound
  - BunkerWallsDownSound
  - OccupyHeight
---

A [`Bunker=yes`](/keys/bunker/#scope-buildingtype) structure holds one vehicle. The Tank Bunker works this way: a tank parked inside fires harder, faster and farther than it does in the open.

## Entering

The player can send a vehicle into a bunker when all of these hold:

- The bunker and the vehicle have the same owner, and the bunker is finished, not being sold, and empty.
- The vehicle is [`Bunkerable=yes`](/keys/bunkerable/#scope-aircrafttype), has a [turret](/keys/turret/) and a primary weapon, and its [`SpeedType`](/keys/speedtype/) is not `Hover`. It is on the ground, carries no passengers, is not held by a parasite and is not under [mind control](/systems/mind-control/#going-into-transports-and-structures).

The cursor shows the enter action over such a bunker and the no-entry action over one that cannot take the vehicle. The vehicle drives onto the bunker and stops. Every 15 frames the bunker then takes one step: it moves any other object off its cells, turns the vehicle toward its middle, drives it onto the middle along a short diagonal track, and turns its hull south. The bunker does not turn the vehicle while another object stands on its cells. Once the hull faces south, the bunker's `SpecialAnim` and `SpecialAnimTwo` art animations play as its walls rise, in their damaged forms when the bunker is at yellow health or lower. One step later the vehicle is inside: it is deselected and [`BunkerWallsUpSound`](/keys/bunkerwallsupsound/#scope-global-rules) plays. A computer player's vehicles enter a bunker only when a team script line sends them; see [Enter tank bunker](/mapping/missions/tmission-enter-tank-bunker/).

## Fighting from a bunker

While it is inside, the vehicle can be selected again and stays on the map. It takes no damage except from warheads with [`PenetratesBunker=yes`](/keys/penetratesbunker/#scope-warheadtype), and those warheads leave the bunker unharmed; any other attack has to destroy the bunker first. It does not drive out toward a target beyond its reach on its own; it forgets the target instead. It still chases, and so leaves the bunker, under an attack order, on a human player's area guard, or on a computer player's hunt. Its shots gain three bonuses:

| Key | Effect |
| --- | --- |
| [`BunkerDamageMultiplier`](/keys/bunkerdamagemultiplier/#scope-global-rules) | Multiplies the damage of each shot. |
| [`BunkerROFMultiplier`](/keys/bunkerrofmultiplier/#scope-global-rules) | Divides the delay after each burst. |
| [`BunkerWeaponRangeBonus`](/keys/bunkerweaponrangebonus/#scope-global-rules) | Adds whole cells to the reach of weapons without arcing projectiles. |

The vehicle sits sunk in the bunker: the bunker's front wall animation, with its art `ZAdjust` and `YSort`, draws over the vehicle's tracks and lower hull, and only the turret and upper hull show above the walls.

## Leaving

Any order that moves the vehicle off the bunker's cells takes it out. The walls go down and [`BunkerWallsDownSound`](/keys/bunkerwallsdownsound/#scope-global-rules) plays. A vehicle destroyed inside leaves the bunker empty with its walls down. A bunker that is destroyed or sold lets its vehicle go where it stands.
