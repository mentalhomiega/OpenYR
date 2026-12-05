---
title: Add Phobos forced weapon choices
category: feature
release: 0.2.0
targets:
- type: system
  id: forced-weapons
  effect: added
- type: system
  id: target-selection
  effect: changed
- type: key
  id: ForceWeapon.Naval.Decloaked
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Cloaked
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Disguised
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.UnderEMP
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.InRange
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.InRange.Overrides
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.InRange.ApplyRangeModifiers
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.InRange.TechnoOnly
  scope: aircrafttype
  effect: added
- type: key
  id: ForceAAWeapon.InRange
  scope: aircrafttype
  effect: added
- type: key
  id: ForceAAWeapon.InRange.Overrides
  scope: aircrafttype
  effect: added
- type: key
  id: ForceAAWeapon.InRange.ApplyRangeModifiers
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Buildings
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Defenses
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Infantry
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Naval.Units
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Units
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.Aircraft
  scope: aircrafttype
  effect: added
- type: key
  id: ForceAAWeapon.Infantry
  scope: aircrafttype
  effect: added
- type: key
  id: ForceAAWeapon.Units
  scope: aircrafttype
  effect: added
- type: key
  id: ForceAAWeapon.Aircraft
  scope: aircrafttype
  effect: added
- type: key
  id: ForceWeapon.InRange.ApplyRangeModifiers
  scope: global-rules
  effect: added
- type: key
  id: ForceWeapon.InRange.TechnoOnly
  scope: global-rules
  effect: added
- type: key
  id: ForceAAWeapon.InRange.ApplyRangeModifiers
  scope: global-rules
  effect: added
credit: [MentalHomiega]
---

Object types now read the Phobos `ForceWeapon` and `ForceAAWeapon` keys, which make an object use a set weapon against cloaked, disguised or EMP-disabled targets, targets within set distances, or targets of a kind. A type without them chooses its weapons as before.
