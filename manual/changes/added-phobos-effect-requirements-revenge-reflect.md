---
title: Add Phobos effect requirements, revenge weapons and reflected damage
category: feature
release: 0.2.0
targets:
- type: system
  id: attached-effect-types
  effect: changed
- type: key
  id: DiscardOn
  effect: changed
- type: key
  id: AttachEffect.CheckOnFirer
  effect: added
- type: key
  id: AttachEffect.Disallowed.Any
  effect: added
- type: key
  id: AttachEffect.Disallowed.Houses
  effect: added
- type: key
  id: AttachEffect.DisallowedGroups
  effect: added
- type: key
  id: AttachEffect.DisallowedMaxCounts
  effect: added
- type: key
  id: AttachEffect.DisallowedMinCounts
  effect: added
- type: key
  id: AttachEffect.DisallowedTypes
  effect: added
- type: key
  id: AttachEffect.IgnoreFromSameSource
  effect: added
- type: key
  id: AttachEffect.Required.Any
  effect: added
- type: key
  id: AttachEffect.Required.Houses
  effect: added
- type: key
  id: AttachEffect.RequiredGroups
  effect: added
- type: key
  id: AttachEffect.RequiredMaxCounts
  effect: added
- type: key
  id: AttachEffect.RequiredMinCounts
  effect: added
- type: key
  id: AttachEffect.RequiredTypes
  effect: added
- type: key
  id: AttachEffect.SameSourceOnly
  effect: added
- type: key
  id: DiscardOn.AIMissions
  effect: added
- type: key
  id: DiscardOn.ConsiderHarvestingAsStationary
  scope: attacheffecttype
  effect: added
- type: key
  id: DiscardOn.ConsiderHarvestingAsStationary
  scope: global-rules
  effect: added
- type: key
  id: DiscardOn.LandTypes
  effect: added
- type: key
  id: DiscardOn.Missions
  effect: added
- type: key
  id: DiscardOn.MoveBasedOnDestination
  scope: attacheffecttype
  effect: added
- type: key
  id: DiscardOn.MoveBasedOnDestination
  scope: global-rules
  effect: added
- type: key
  id: DiscardOn.RangeOverride
  effect: added
- type: key
  id: DiscardOn.Sequences
  effect: added
- type: key
  id: DiscardOn.Sequences.Immediate
  scope: attacheffecttype
  effect: added
- type: key
  id: DiscardOn.Sequences.Immediate
  scope: global-rules
  effect: added
- type: key
  id: ReflectDamage
  effect: added
- type: key
  id: ReflectDamage.AffectsHouse
  effect: added
- type: key
  id: ReflectDamage.AffectsHouses
  effect: added
- type: key
  id: ReflectDamage.Chance
  effect: added
- type: key
  id: ReflectDamage.Delay
  effect: added
- type: key
  id: ReflectDamage.Multiplier
  effect: added
- type: key
  id: ReflectDamage.Override
  effect: added
- type: key
  id: ReflectDamage.UseInvokerAsOwner
  effect: added
- type: key
  id: ReflectDamage.Warhead
  effect: added
- type: key
  id: ReflectDamage.Warhead.Detonate
  effect: added
- type: key
  id: RevengeWeapon
  scope: aircrafttype
  effect: added
- type: key
  id: RevengeWeapon
  scope: attacheffecttype
  effect: added
- type: key
  id: RevengeWeapon.AffectsHouse
  scope: aircrafttype
  effect: added
- type: key
  id: RevengeWeapon.AffectsHouse
  scope: attacheffecttype
  effect: added
- type: key
  id: RevengeWeapon.AffectsHouses
  scope: aircrafttype
  effect: added
- type: key
  id: RevengeWeapon.AffectsHouses
  scope: attacheffecttype
  effect: added
- type: key
  id: RevengeWeapon.UseInvokerAsOwner
  effect: added
- type: key
  id: SuppressReflectDamage
  effect: added
- type: key
  id: SuppressReflectDamage.Groups
  effect: added
- type: key
  id: SuppressReflectDamage.Types
  effect: added
- type: key
  id: SuppressRevengeWeapons
  effect: added
- type: key
  id: SuppressRevengeWeapons.Types
  effect: added
credit: [MentalHomiega]
---

Weapons can now require or forbid Phobos attached effects on their target or firer before they fire. Attached effects can reflect damage back to attackers, object types and effects can set off revenge weapons on the object that destroys them, and warheads can suppress both. Every Phobos `DiscardOn` condition now ends effects, with the mission, land type, sequence and range settings. [Attached effect types](/systems/attached-effect-types/) describes them. Rules without these keys work as before.
