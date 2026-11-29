---
title: Add the Phobos airburst and split targeting keys
category: feature
release: 0.2.0
targets:
- type: system
  id: projectile-flight
  effect: changed
- type: key
  id: RetargetAccuracy
  effect: changed
- type: key
  id: Splits.TargetingDistance
  effect: added
- type: key
  id: Splits.TargetCellRange
  effect: added
- type: key
  id: Airburst.RandomClusters
  effect: added
- type: key
  id: Airburst.TargetAsSource
  effect: added
- type: key
  id: AirburstWeapon.SourceScatterMin
  effect: added
- type: key
  id: AirburstWeapon.SourceScatterMax
  effect: added
- type: key
  id: Splits.TargetingDistance.Cylindrical
  scope: bullettype
  effect: added
- type: key
  id: Splits.TargetingDistance.Cylindrical
  scope: global-rules
  effect: added
- type: key
  id: Splits.AllowRepeatTargets
  scope: bullettype
  effect: added
- type: key
  id: Splits.AllowRepeatTargets
  scope: global-rules
  effect: added
- type: key
  id: Splits.UseWeaponTargeting
  scope: bullettype
  effect: added
- type: key
  id: Splits.UseWeaponTargeting
  scope: global-rules
  effect: added
- type: key
  id: Airburst.UseCluster
  scope: bullettype
  effect: added
- type: key
  id: Airburst.UseCluster
  scope: global-rules
  effect: added
- type: key
  id: Airburst.TargetAsSource.SkipHeight
  scope: bullettype
  effect: added
- type: key
  id: Airburst.TargetAsSource.SkipHeight
  scope: global-rules
  effect: added
- type: key
  id: AirburstWeapon.ApplyFirepowerMult
  scope: bullettype
  effect: added
- type: key
  id: AirburstWeapon.ApplyFirepowerMult
  scope: global-rules
  effect: added
credit: [MentalHomiega]
---

Splitting and `Airburst=yes` projectiles now read the Phobos keys that set how far bomblets look for targets, whether they can repeat targets or follow the weapon's targeting, which cells an airburst covers, where bomblets start, and whether they carry the firer's firepower. Projectiles without them behave as before.
