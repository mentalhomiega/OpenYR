---
title: Projectile pieces, terrain and parachutes
summary: "Phobos keys for what a projectile throws out where it bursts, the land or water that stops it, and bombs on a parachute."
category: weapons-projectiles
keys:
  - MissileKeepTargetCoord
  - Shrapnel.UseWeaponTargeting
  - Shrapnel.IgnoreHitBuildings
  - AirburstWeapon.UseFiringEffects
  - Anim
  - Report
  - AirburstWeapon.HeadToTarget
  - AirburstWeapon.RadialFireSegments
  - ReturnWeapon
  - ReturnWeapon.ApplyFirepowerMult
  - SubjectToLand
  - SubjectToWater
  - SubjectToLand.Detonate
  - SubjectToWater.Detonate
  - Level
  - Parachuted
  - Parachuted.FallRate
  - Parachuted.MaxFallRate
  - ParachuteMaxFallRate
  - BombParachute
  - MissileSafetyAltitude
  - VerticalInitialFacing
  - Voxel
  - ZAdjust
related:
  - type: system
    id: projectile-flight
  - type: system
    id: projectile-trajectories
---

These keys go in a projectile's section. They follow the Phobos documentation's [Projectiles](https://phobos.readthedocs.io/en/latest/Fixed-or-Improved-Logics.html#projectiles) section. A key marked with a star also has a default for all projectiles, under the same name, in `[CombatDamage]`, or in `[General]` for `MissileKeepTargetCoord`.

## Shrapnel, bomblets and return shots

| Key | Default | Effect |
|---|---|---|
| `Shrapnel.UseWeaponTargeting`* | `no` | Shrapnel goes only to objects its weapon can target and harm. |
| `Shrapnel.IgnoreHitBuildings`* | `no` | A structure takes one piece of shrapnel, not one for each of its cells. |
| `AirburstWeapon.UseFiringEffects`* | `no` | Each bomblet shows the `Anim` and plays the `Report` of its weapon where it starts. |
| `AirburstWeapon.HeadToTarget`* | `no` | A bomblet starts toward its target, at the speed of its weapon. Without it the bomblet falls. |
| `AirburstWeapon.RadialFireSegments` | `0` | The bomblets leave in a fan of half a circle with this many directions. |
| `ReturnWeapon` | none | A weapon fired back at the firer from where the projectile bursts. |
| `ReturnWeapon.ApplyFirepowerMult`* | `no` | The firepower of the firer also counts for the return shot. |

## Land and water

| Key | Default | Effect |
|---|---|---|
| `SubjectToLand`, `SubjectToWater` | not set | With `yes`, the projectile cannot cross land or water. The firer does not fire when such a cell is in the way, and looks for a place with a clear shot. Beach counts as water. |
| `SubjectToLand.Detonate`, `SubjectToWater.Detonate` | `yes`, `yes` | The projectile bursts on such a cell if it gets there all the same. |

Without these two keys, a projectile with `Level=yes`, such as a torpedo, bursts where it reaches a tile that is not water, as in the original game.

## Flight

| Key | Default | Effect |
|---|---|---|
| `Parachuted` | `no` | The projectile drops straight down on a parachute. |
| `Parachuted.FallRate` | `1` | How much faster it falls each frame. |
| `Parachuted.MaxFallRate` | `[General]` `ParachuteMaxFallRate` | Its fastest fall. |
| `BombParachute` | `[General]` `BombParachute` | The parachute animation. |
| `MissileKeepTargetCoord`* | `no` | A missile that loses its target flies on to where the target was. Without it the missile climbs to its safety altitude. |
| `MissileSafetyAltitude` | `[General]` `MissileSafetyAltitude` | That altitude for this projectile. |
| `VerticalInitialFacing` | `yes` for `Voxel=yes` | The projectile starts nose down when its target is lower than the firer, and level otherwise. With `no` it starts at the usual slight angle. |
| `ZAdjust` (art) | `0` | Moves the image to the front, or to the back with a negative number. |
