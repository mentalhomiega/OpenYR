---
key: Crit.AnimList.PickRandom
summary: "With yes, the critical hit animation is picked from Crit.AnimList at random."
see_also: ["system:critical-hits"]
when_omitted:
  kind: value
  value: "no"
---

Picks the [`Crit.AnimList`](/keys/crit.animlist/) entry at random instead of by damage, or instead of the first entry on each object hit with `Crit.AnimOnAffectedTargets=yes`. An `EMEffect=yes` warhead picks at random without it. See [Animations](/systems/critical-hits/#animations).
