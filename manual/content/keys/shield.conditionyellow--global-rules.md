---
key: Shield.ConditionYellow
scope: global-rules
summary: "The fraction of strength at or below which a shield counts as yellow, for shield types that do not say."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "ConditionYellow."
---

Set it in `[AudioVisual]`. A shield type's own [`ConditionYellow`](/keys/conditionyellow/#scope-shieldtype) takes precedence. Fractions only; a number above 1 is not read as a hit point count. See [Strength bar](/systems/shields/#strength-bar).
