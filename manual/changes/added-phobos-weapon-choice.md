---
title: Add MultiWeapon and the Phobos keys for targets
category: feature
release: 0.2.0
targets:
- type: system
  id: weapon-choice
  effect: added
- type: key
  id: MultiWeapon.SelectCount
  effect: added
- type: key
  id: MultiWeapon.IsSecondary
  effect: added
- type: key
  id: KeepTargetOnMove
  effect: added
- type: key
  id: KeepTargetOnMove.Weapon
  effect: added
- type: key
  id: KeepTargetOnMove.NoMorePursuit
  effect: added
- type: key
  id: KeepTargetOnMove.ExtraDistance
  effect: added
- type: key
  id: DefaultToGuardArea.Modes
  effect: added
- type: key
  id: DefaultToGuardArea.AIModes
  effect: added
- type: key
  id: AllowAirstrike
  effect: added
- type: key
  id: AirstrikeTargets
  effect: added
- type: key
  id: NoTurret.TrackTarget
  scope: global-rules
  effect: added
- type: key
  id: NoTurret.TrackTarget
  scope: technotype
  effect: added
- type: key
  id: TurretResponse
  effect: added
- type: key
  id: NoAmmoWeapons
  effect: added
- type: key
  id: NoAmmoWeapons.IgnoreNeverUse
  effect: added
- type: key
  id: MultiWeapon
  scope: technotype
  effect: added
credit: [MentalHomiega]
---

A unit without a turret for each weapon can pick among many weapons, use others while it is out of ammunition, keep its target on the move and turn its body to it. Warheads and types can also decide what an airstrike can be called on. [Weapon choice and targets](/systems/weapon-choice/) lists the keys.
