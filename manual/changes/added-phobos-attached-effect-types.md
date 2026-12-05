---
title: Add Phobos attached effect types
category: feature
release: 0.2.0
targets:
- type: system
  id: attached-effect-types
  effect: added
- type: key
  id: AffectTypes
  effect: added
- type: key
  id: AffectsTarget
  effect: added
- type: key
  id: Animation
  effect: added
- type: key
  id: Animation.OfflineAction
  effect: added
- type: key
  id: Animation.ResetOnReapply
  effect: added
- type: key
  id: Animation.TemporalAction
  effect: added
- type: key
  id: Animation.UseInvokerAsOwner
  effect: added
- type: key
  id: ArmorMultiplier
  effect: added
- type: key
  id: ArmorMultiplier.AffectsHouse
  effect: added
- type: key
  id: ArmorMultiplier.AllowWarheads
  effect: added
- type: key
  id: ArmorMultiplier.Chance
  effect: added
- type: key
  id: ArmorMultiplier.Delay
  effect: added
- type: key
  id: ArmorMultiplier.DisallowWarheads
  effect: added
- type: key
  id: ArmorMultiplier.HitAnim
  effect: added
- type: key
  id: AttachEffect.AttachTypes
  effect: added
- type: key
  id: AttachEffect.CumulativeRefreshAll
  effect: added
- type: key
  id: AttachEffect.CumulativeRefreshAll.OnAttach
  effect: added
- type: key
  id: AttachEffect.CumulativeRefreshSameSourceOnly
  effect: added
- type: key
  id: AttachEffect.CumulativeRemoveMaxCounts
  effect: added
- type: key
  id: AttachEffect.CumulativeRemoveMinCounts
  effect: added
- type: key
  id: AttachEffect.CumulativeSourceMaxCount
  effect: added
- type: key
  id: AttachEffect.Delays
  effect: added
- type: key
  id: AttachEffect.DurationOverrides
  effect: added
- type: key
  id: AttachEffect.InitialDelays
  effect: added
- type: key
  id: AttachEffect.RecreationDelays
  effect: added
- type: key
  id: AttachEffect.RemoveGroups
  effect: added
- type: key
  id: AttachEffect.RemoveTypes
  effect: added
- type: key
  id: AttachEffect.ReplaceLongerDuration
  effect: added
- type: key
  id: Cloakable
  scope: attacheffecttype
  effect: added
- type: key
  id: Crit.AllowWarheads
  effect: added
- type: key
  id: Crit.DisallowWarheads
  effect: added
- type: key
  id: Crit.ExtraChance
  effect: added
- type: key
  id: Crit.Multiplier
  effect: added
- type: key
  id: Cumulative
  effect: added
- type: key
  id: Cumulative.MaxCount
  effect: added
- type: key
  id: DisableWeapons
  effect: added
- type: key
  id: DiscardOn
  effect: added
- type: key
  id: DiscardOn.Ammo.MaximumAmount
  effect: added
- type: key
  id: DiscardOn.Ammo.MinimumAmount
  effect: added
- type: key
  id: DiscardOn.Firing.Count
  effect: added
- type: key
  id: DiscardOn.Health.AbovePercent
  effect: added
- type: key
  id: DiscardOn.Health.BelowPercent
  effect: added
- type: key
  id: DiscardOn.OwnerChange.ComputerToHuman
  effect: added
- type: key
  id: DiscardOn.OwnerChange.HumanToComputer
  effect: added
- type: key
  id: DiscardOn.ReceivedDamage.AffectsHouse
  effect: added
- type: key
  id: DiscardOn.ReceivedDamage.Count
  effect: added
- type: key
  id: Duration
  scope: attacheffecttype
  effect: added
- type: key
  id: Duration.ApplyArmorMultOnTarget
  effect: added
- type: key
  id: Duration.ApplyFirepowerMult
  effect: added
- type: key
  id: ExpireWeapon
  effect: added
- type: key
  id: ExpireWeapon.CumulativeOnlyOnce
  effect: added
- type: key
  id: ExpireWeapon.TriggerOn
  effect: added
- type: key
  id: ExpireWeapon.UseInvokerAsOwner
  effect: added
- type: key
  id: FirepowerMultiplier
  effect: added
- type: key
  id: ForceDecloak
  effect: added
- type: key
  id: Groups
  effect: added
- type: key
  id: IgnoreTypes
  effect: added
- type: key
  id: PenetratesForceShield
  effect: added
- type: key
  id: PenetratesIronCurtain
  effect: added
- type: key
  id: Powered
  scope: attacheffecttype
  effect: added
- type: key
  id: ROFMultiplier
  effect: added
- type: key
  id: ROFMultiplier.ApplyOnCurrentTimer
  effect: added
- type: key
  id: SpeedMultiplier
  effect: added
- type: key
  id: Unkillable
  effect: added
- type: key
  id: WeaponRange.AllowWeapons
  effect: added
- type: key
  id: WeaponRange.DisallowWeapons
  effect: added
- type: key
  id: WeaponRange.ExtraRange
  effect: added
- type: key
  id: WeaponRange.Multiplier
  effect: added
credit: [MentalHomiega]
---

Object types, weapons and warheads can now attach Phobos attached effect types, declared in `[AttachEffectTypes]`, which change an object's firepower, armor, speed, reload, weapon range, cloaking and critical hit chance, stop it firing or dying, and end on timers, discard conditions or removal. Firers' effects now change critical hit chances, and a warhead without critical hit damage, warhead or animations deals no critical hits. [Attached effect types](/systems/attached-effect-types/) lists what is supported. Rules without these keys work as before.
