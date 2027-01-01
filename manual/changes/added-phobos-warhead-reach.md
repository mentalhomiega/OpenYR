---
title: Add the Phobos keys for the reach and damage of warheads
category: feature
release: 0.2.0
targets:
- type: system
  id: warhead-effects
  effect: added
- type: key
  id: AffectsAir
  effect: added
- type: key
  id: AffectsGround
  effect: added
- type: key
  id: AffectsUnderground
  effect: added
- type: key
  id: CellSpread.Cylinder
  effect: added
- type: key
  id: AffectsNeutral
  effect: added
- type: key
  id: AffectsVeterancy
  effect: added
- type: key
  id: AffectsAbovePercent
  effect: added
- type: key
  id: AffectsBelowPercent
  effect: added
- type: key
  id: AffectsInvokerOnly
  effect: added
- type: key
  id: AffectsInvokerOnly.Reverse
  effect: added
- type: key
  id: AffectsInvokerOnly.IgnoreInvokerState
  scope: global-rules
  effect: added
- type: key
  id: AffectsInvokerOnly.IgnoreInvokerState
  scope: warheadtype
  effect: added
- type: key
  id: AllowDamageOnSelf
  scope: global-rules
  effect: added
- type: key
  id: AllowDamageOnSelf
  scope: warheadtype
  effect: added
- type: key
  id: MergeBuildingDamage
  scope: global-rules
  effect: added
- type: key
  id: MergeBuildingDamage
  scope: warheadtype
  effect: added
- type: key
  id: DamageOwnerMultiplier
  scope: global-rules
  effect: added
- type: key
  id: DamageOwnerMultiplier
  scope: warheadtype
  effect: added
- type: key
  id: DamageAlliesMultiplier
  scope: global-rules
  effect: added
- type: key
  id: DamageAlliesMultiplier
  scope: warheadtype
  effect: added
- type: key
  id: DamageEnemiesMultiplier
  scope: global-rules
  effect: added
- type: key
  id: DamageEnemiesMultiplier
  scope: warheadtype
  effect: added
- type: key
  id: DamageOwnerMultiplier.NotAffectsEnemies
  effect: added
- type: key
  id: DamageAlliesMultiplier.NotAffectsEnemies
  effect: added
- type: key
  id: DamageOwnerMultiplier.Berzerk
  scope: global-rules
  effect: added
- type: key
  id: DamageOwnerMultiplier.Berzerk
  scope: warheadtype
  effect: added
- type: key
  id: DamageAlliesMultiplier.Berzerk
  scope: global-rules
  effect: added
- type: key
  id: DamageAlliesMultiplier.Berzerk
  scope: warheadtype
  effect: added
- type: key
  id: DamageEnemiesMultiplier.Berzerk
  scope: global-rules
  effect: added
- type: key
  id: DamageEnemiesMultiplier.Berzerk
  scope: warheadtype
  effect: added
- type: key
  id: DamageSourceHealthMultiplier
  effect: added
- type: key
  id: DamageTargetHealthMultiplier
  effect: added
- type: key
  id: CanKill
  effect: added
- type: key
  id: Rocker.AmplitudeMultiplier
  effect: added
- type: key
  id: Rocker.AmplitudeOverride
  effect: added
- type: key
  id: Nonprovocative
  effect: added
credit: [MentalHomiega]
---

A warhead can leave out objects in the air or on the ground, reach vehicles underground, and act only on objects of a rank, strength or owner. Its damage can differ between own, allied and enemy targets, and it can spare the last point of strength. [Warhead conditions and effects](/systems/warhead-effects/) describes the keys.
