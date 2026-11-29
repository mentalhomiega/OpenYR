---
key: Crit.AnimList
summary: "Animations the burst shows instead of AnimList when a critical hit lands, or on each object hit."
see_also: ["system:critical-hits", "Crit.AnimList.PickRandom", "Crit.AnimList.CreateAll"]
when_omitted:
  kind: value
  value: "none"
---

When a critical hit lands on at least one object, the burst's animation comes from this list instead of `AnimList`, picked by damage as `AnimList` is. With [`Crit.AnimOnAffectedTargets=yes`](/keys/crit.animonaffectedtargets/#scope-warheadtype), the burst keeps its `AnimList` animation and this list plays on each object hit instead. See [Animations](/systems/critical-hits/#animations).
