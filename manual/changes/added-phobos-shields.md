---
title: Add Phobos shields (ShieldType)
category: feature
release: 0.2.0
targets:
- type: key
  id: AbsorbOverDamage
  effect: added
- type: key
  id: AbsorbPercent
  effect: added
- type: key
  id: ApplyArmorMult
  effect: added
- type: key
  id: BreakAnim
  effect: added
- type: key
  id: BreakWeapon
  effect: added
- type: key
  id: HitAnim
  effect: added
- type: key
  id: HitFlash
  effect: added
- type: key
  id: HitFlash.Black
  effect: added
- type: key
  id: HitFlash.Blue
  effect: added
- type: key
  id: HitFlash.FixedSize
  effect: added
- type: key
  id: HitFlash.Green
  effect: added
- type: key
  id: HitFlash.Red
  effect: added
- type: key
  id: ImmuneToBerserk
  effect: added
  scope: shieldtype
- type: key
  id: InheritArmor.Allowed
  effect: added
- type: key
  id: InheritArmor.Disallowed
  effect: added
- type: key
  id: InheritArmorFromTechno
  effect: added
- type: key
  id: InitialStrength
  effect: added
- type: key
  id: PassPercent
  effect: added
- type: key
  id: ReceivedDamage.Maximum
  effect: added
- type: key
  id: ReceivedDamage.Minimum
  effect: added
- type: key
  id: Respawn
  effect: added
- type: key
  id: Respawn.Anim
  effect: added
- type: key
  id: Respawn.Rate
  effect: added
- type: key
  id: Respawn.RestartInCombat
  effect: added
- type: key
  id: Respawn.RestartInCombatDelay
  effect: added
- type: key
  id: Respawn.Weapon
  effect: added
- type: key
  id: SelfHealing.EnabledBy
  effect: added
- type: key
  id: SelfHealing.RestartInCombat
  effect: added
- type: key
  id: SelfHealing.RestartInCombatDelay
  effect: added
- type: key
  id: Shield.AbsorbPercent
  effect: added
- type: key
  id: Shield.AffectTypes
  effect: added
- type: key
  id: Shield.Break
  effect: added
- type: key
  id: Shield.Break.Types
  effect: added
- type: key
  id: Shield.BreakAnim
  effect: added
- type: key
  id: Shield.BreakWeapon
  effect: added
- type: key
  id: Shield.HitAnim
  effect: added
- type: key
  id: Shield.HitFlash
  effect: added
- type: key
  id: Shield.PassPercent
  effect: added
- type: key
  id: Shield.Penetrate
  effect: added
- type: key
  id: Shield.Penetrate.Types
  effect: added
- type: key
  id: Shield.ReceivedDamage.MaxMultiplier
  effect: added
- type: key
  id: Shield.ReceivedDamage.Maximum
  effect: added
- type: key
  id: Shield.ReceivedDamage.MinMultiplier
  effect: added
- type: key
  id: Shield.ReceivedDamage.Minimum
  effect: added
- type: key
  id: Shield.SkipHitAnim
  effect: added
- type: key
  id: ShieldApplyArmorMult
  effect: added
- type: key
  id: ShieldType
  effect: added
- type: key
  id: Armor
  scope: shieldtype
  effect: added
- type: key
  id: Powered
  scope: shieldtype
  effect: added
- type: key
  id: SelfHealing
  scope: shieldtype
  effect: added
- type: key
  id: SelfHealing.Rate
  scope: shieldtype
  effect: added
- type: key
  id: Strength
  scope: shieldtype
  effect: added
credit: [MentalHomiega]
---

Techno types can now carry a Phobos shield with `ShieldType`: a second strength pool with its own armor that takes hits first, breaks, heals and comes back, with the shield type keys, the warhead `Shield.*` keys and `[CombatDamage]` `ShieldApplyArmorMult`. [Shields](/systems/shields/) lists what is supported. Objects whose type names no shield type work as before.
