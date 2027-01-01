---
title: Add Phobos keys for the flight of projectiles
category: feature
release: 0.2.0
targets:
- type: key
  id: Arcing.AllowElevationInaccuracy
  effect: added
- type: key
  id: Vertical.AircraftFix
  effect: added
- type: key
  id: ProjectileRange.ApplyModifiers
  effect: added
- type: key
  id: MissileSpawnAttackCell
  effect: added
- type: system
  id: projectile-flight
  effect: changed
credit: [MentalHomiega]
---

With `Arcing.AllowElevationInaccuracy=no` an arcing shot lands on its target on higher or lower ground. `Vertical.AircraftFix` lets a `Vertical` bomb of an aircraft drop straight down. `ProjectileRange.ApplyModifiers` applies range bonuses to `ProjectileRange` too, and `MissileSpawnAttackCell` sends a spawned missile to the center of the target cell. The last three are on for rules written for Phobos.
