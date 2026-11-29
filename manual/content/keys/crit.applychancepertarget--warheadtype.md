---
key: Crit.ApplyChancePerTarget
scope: warheadtype
summary: "With yes, each object the burst reaches gets its own critical hit roll."
see_also: ["system:critical-hits"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Crit.ApplyChancePerTarget, which is no by default."
---

Normally one roll decides whether a critical hit lands on every object the burst reaches. With `yes`, each object is rolled for on its own, so a burst can land on some objects and miss others. See [The chance](/systems/critical-hits/#the-chance).
