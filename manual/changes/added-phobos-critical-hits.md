---
title: Add Phobos critical hits
category: feature
release: 0.2.0
targets:
- type: system
  id: critical-hits
  effect: added
- type: key
  id: Crit.ActiveChanceAnims
  effect: added
- type: key
  id: Crit.AffectsAbovePercent
  effect: added
- type: key
  id: Crit.AffectsBelowPercent
  effect: added
- type: key
  id: Crit.AffectsHouse
  effect: added
- type: key
  id: Crit.AffectsTarget
  effect: added
- type: key
  id: Crit.AnimList
  effect: added
- type: key
  id: Crit.AnimList.CreateAll
  effect: added
- type: key
  id: Crit.AnimList.PickRandom
  effect: added
- type: key
  id: Crit.AnimOnAffectedTargets
  effect: added
- type: key
  id: Crit.ApplyChancePerTarget
  effect: added
- type: key
  id: Crit.Chance
  effect: added
- type: key
  id: Crit.ExtraDamage
  effect: added
- type: key
  id: Crit.ExtraDamage.ApplyFirepowerMult
  effect: added
- type: key
  id: Crit.SuppressWhenIntercepted
  effect: added
- type: key
  id: Crit.Warhead
  effect: added
- type: key
  id: Crit.Warhead.FullDetonation
  effect: added
- type: key
  id: ImmuneToCrit
  effect: added
- type: key
  id: VeteranCritChance
  effect: added
credit: [MentalHomiega]
---

Warheads can now deal chance-based critical hits with the Phobos `Crit` keys, and types and shield types can be made immune with `ImmuneToCrit`. The `CRITIMMUNE` and `CRITCHANCE` veteran abilities are recognised. [Critical hits](/systems/critical-hits/) lists what is supported. Warheads without `Crit.Chance` make no extra random rolls and work as before.
