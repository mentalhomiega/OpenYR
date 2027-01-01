---
title: Add what Phobos warheads do to what they destroy
category: feature
release: 0.2.0
targets:
- type: system
  id: warhead-effects
  effect: changed
- type: key
  id: KillWeapon
  effect: added
- type: key
  id: KillWeapon.AffectsHouse
  effect: added
- type: key
  id: KillWeapon.AffectsTarget
  effect: added
- type: key
  id: KillWeapon.OnFirer
  effect: added
- type: key
  id: KillWeapon.OnFirer.AffectsHouse
  effect: added
- type: key
  id: KillWeapon.OnFirer.AffectsTarget
  effect: added
- type: key
  id: PreventCrewEscape
  effect: added
- type: key
  id: PreventPassengerEscape
  effect: added
- type: key
  id: PreventOccupantEscape
  effect: added
- type: key
  id: NotHuman.DeathSequence
  effect: added
- type: key
  id: SuppressKillWeapons
  effect: added
- type: key
  id: SuppressKillWeapons.Types
  effect: added
credit: [MentalHomiega]
---

A warhead can set off a weapon on each object it destroys or on the firer, keep crews, passengers and garrisons from escaping, and choose the death sequence of soldiers with `NotHuman=yes`. [Warhead conditions and effects](/systems/warhead-effects/#what-a-warhead-destroys) describes the keys.
