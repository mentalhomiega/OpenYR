---
title: Turn animations into units (CreateUnit)
category: feature
release: 0.2.0
targets:
- type: key
  id: CreateUnit
  effect: added
- type: key
  id: CreateUnit.Owner
  effect: added
- type: key
  id: CreateUnit.RequireOwner
  effect: added
- type: key
  id: CreateUnit.RemapAnim
  effect: added
- type: key
  id: CreateUnit.Mission
  effect: added
- type: key
  id: CreateUnit.AIMission
  effect: added
- type: key
  id: CreateUnit.Facing
  effect: added
- type: key
  id: CreateUnit.RandomFacing
  effect: added
- type: key
  id: CreateUnit.InheritFacings
  effect: added
- type: key
  id: CreateUnit.InheritTurretFacings
  effect: added
- type: key
  id: CreateUnit.AlwaysSpawnOnGround
  effect: added
- type: key
  id: CreateUnit.SpawnParachutedInAir
  effect: added
- type: key
  id: CreateUnit.ConsiderPathfinding
  effect: added
- type: key
  id: CreateUnit.SpawnAnim
  effect: added
- type: key
  id: CreateUnit.SpawnHeight
  effect: added
credit: [MentalHomiega]
---

An animation in `artmd.ini` can set `CreateUnit` to become a vehicle, soldier or aircraft when it ends. The `CreateUnit.*` keys choose its owner, facing, mission, height and placement; the unit of a destroy animation can take the destroyed vehicle's facings.
