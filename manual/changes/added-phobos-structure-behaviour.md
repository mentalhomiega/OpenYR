---
title: Add further structure keys of Phobos
category: feature
release: 0.2.0
targets:
- type: key
  id: ConsideredVehicle
  effect: added
- type: key
  id: IsDestroyableObstacle
  effect: added
- type: key
  id: BuildingRadioLink.SyncOwner
  scope: buildingtype
  effect: added
- type: key
  id: BuildingRadioLink.SyncOwner
  scope: global-rules
  effect: added
- type: key
  id: RevealToAll.Radius
  effect: added
- type: key
  id: DeployFireDelay
  effect: added
- type: key
  id: GuardRetryDelay
  effect: added
- type: key
  id: BuildingGuardRetryDelay
  effect: added
- type: key
  id: SpyEffect.VictimSuperWeapon
  effect: added
- type: key
  id: SpyEffect.InfiltratorSuperWeapon
  effect: added
credit: [MentalHomiega]
---

Structures in `rulesmd.ini` can count as vehicles or as obstacles, keep docked units when captured, fire a weapon on a deploy order, look for targets more often, and fire superweapons when a spy enters.
