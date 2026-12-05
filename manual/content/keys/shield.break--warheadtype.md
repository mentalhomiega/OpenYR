---
key: Shield.Break
scope: warheadtype
summary: "With yes, the warhead breaks an active shield before its damage lands."
see_also: ["system:shields", "Shield.Break.Types", "Shield.BreakAnim", "Shield.BreakWeapon"]
when_omitted:
  kind: value
  value: "no"
---

A `Shield.Break=yes` warhead breaks the active shield of an object it hits, and its damage then reaches the object. It needs a `Verses` above 0% against the shield armor unless it is `EffectsRequireVerses=no`, and [`Shield.Break.Types`](/keys/shield.break.types/) limits it to some shield types. See [Breaking](/systems/shields/#breaking).
