---
title: Add Phobos country effects and attached effect laser trails
category: feature
release: 0.2.0
targets:
- type: system
  id: attached-effect-types
  effect: changed
- type: system
  id: laser-trails
  effect: changed
- type: key
  id: AttachEffect.AttachTypes
  scope: housetype
  effect: added
- type: key
  id: AttachEffect.DurationOverrides
  scope: housetype
  effect: added
- type: key
  id: AttachEffect.Delays
  scope: housetype
  effect: added
- type: key
  id: AttachEffect.InitialDelays
  scope: housetype
  effect: added
- type: key
  id: AttachEffect.RecreationDelays
  scope: housetype
  effect: added
- type: key
  id: AttachEffect.AttachOnOwnerChange
  effect: added
- type: key
  id: AttachEffects.AttachOnOwnerChange
  effect: added
- type: key
  id: LaserTrail.Type
  effect: added
- type: key
  id: CanTarget
  scope: weapontype
  effect: changed
credit: [MentalHomiega]
---

Countries can now give every object of their houses Phobos attached effects, and an attached effect can draw a laser trail. A projectile's `ShrapnelWeapon` now skips objects that its `CanTarget`, `CanTargetHouses` or attached effect requirements refuse. [Attached effect types](/systems/attached-effect-types/) describes them. Rules without these keys work as before.
