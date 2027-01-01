---
title: Warhead conditions and effects
summary: "The Phobos keys that decide which objects a warhead acts on, how much it hurts them, and what else it does to them."
category: combat-targeting
keys:
  - AffectsAir
  - AffectsGround
  - AffectsUnderground
  - CellSpread.Cylinder
  - AffectsNeutral
  - AffectsVeterancy
  - AffectsAbovePercent
  - AffectsBelowPercent
  - AffectsInvokerOnly
  - AffectsInvokerOnly.Reverse
  - AffectsInvokerOnly.IgnoreInvokerState
  - AllowDamageOnSelf
  - MergeBuildingDamage
  - DamageOwnerMultiplier
  - DamageAlliesMultiplier
  - DamageEnemiesMultiplier
  - DamageSourceHealthMultiplier
  - DamageTargetHealthMultiplier
  - CanKill
  - Rocker.AmplitudeMultiplier
  - Rocker.AmplitudeOverride
  - Nonprovocative
related:
  - systems/warheads
  - systems/critical-hits
---

These keys come from Phobos and work on any warhead. A warhead that sets none of them works as described under [Warheads](/systems/warheads/).

## Which objects a warhead acts on

[`AffectsAir`](/keys/affectsair/) and [`AffectsGround`](/keys/affectsground/) turn off the damage to objects in the air or on the ground, and [`AffectsUnderground`](/keys/affectsunderground/) adds vehicles that are digging. With [`CellSpread.Cylinder`](/keys/cellspread.cylinder/) the height of an object no longer counts as distance.

A target must also meet the other conditions. They test its owner ([`AffectsNeutral`](/keys/affectsneutral/)), its rank ([`AffectsVeterancy`](/keys/affectsveterancy/)) and the strength it has left ([`AffectsAbovePercent`](/keys/affectsabovepercent/), [`AffectsBelowPercent`](/keys/affectsbelowpercent/)). [`AffectsInvokerOnly`](/keys/affectsinvokeronly/) limits the warhead to the object that fired it. The firer takes area damage only with `DamageSelf` or [`AllowDamageOnSelf`](/keys/allowdamageonself/).

A target that fails a condition takes no damage at all, and no other effect of the warhead reaches it.

## Damage

The damage is multiplied for targets of the firer's own house, of its allies and of its enemies. Each of the three multipliers has a version in `[CombatDamage]` for every warhead, one for firers that are berzerk, and one for warheads with `AffectsEnemies=no`. [`DamageSourceHealthMultiplier`](/keys/damagesourcehealthmultiplier/) and [`DamageTargetHealthMultiplier`](/keys/damagetargethealthmultiplier/) add to the multiplier by the strength the firer and the target have left. A hit that does damage never drops below 1 point.

A blast hurts a structure once for each of its cells in reach. [`MergeBuildingDamage`](/keys/mergebuildingdamage/) adds these hits up into one. [`CanKill`](/keys/cankill/)`=no` leaves every target at least 1 point of strength.

A target does not fire back at a [`Nonprovocative`](/keys/nonprovocative/) warhead, and its owner gets no warning.
