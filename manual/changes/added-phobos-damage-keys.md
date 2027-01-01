---
title: Add Phobos keys for healing, shrapnel and zero damage
category: feature
release: 0.2.0
targets:
- type: key
  id: ApplyModifiersOnNegativeDamage
  effect: added
- type: key
  id: Shrapnel.ObeyWarheadTriggerConditions
  effect: added
- type: key
  id: CanC4.AllowZeroDamage
  effect: added
- type: system
  id: warhead-effects
  effect: changed
credit: [MentalHomiega]
---

`ApplyModifiersOnNegativeDamage` makes `Verses` count for healing. `Shrapnel.ObeyWarheadTriggerConditions` holds back shrapnel when the warhead does not act on its target. `CanC4.AllowZeroDamage` lets a structure with `CanC4=no` take no damage at all from a weak hit.
