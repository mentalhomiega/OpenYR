---
key: Shield.ConditionRed
scope: global-rules
summary: "The fraction of strength at or below which a shield counts as red, for shield types that do not say."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "ConditionRed."
---

Set it in `[AudioVisual]`. A shield type's own [`ConditionRed`](/keys/conditionred/#scope-shieldtype) takes precedence. See [Strength bar](/systems/shields/#strength-bar).
