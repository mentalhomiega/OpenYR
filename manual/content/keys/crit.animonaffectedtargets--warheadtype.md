---
key: Crit.AnimOnAffectedTargets
scope: warheadtype
summary: "With yes, Crit.AnimList plays on each object hit and the burst keeps its AnimList animation."
see_also: ["system:critical-hits"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Crit.AnimOnAffectedTargets, which is no by default."
---

Each object a critical hit lands on shows the first [`Crit.AnimList`](/keys/crit.animlist/) entry, a random one with `Crit.AnimList.PickRandom=yes` or `EMEffect=yes`, or all of them with `Crit.AnimList.CreateAll=yes`. The burst itself shows its normal `AnimList` animation. See [Animations](/systems/critical-hits/#animations).
