---
key: ConditionRed
scope: shieldtype
label: Shield red threshold
summary: "The fraction of its Strength at or below which the shield counts as red."
see_also: ["system:shields", "Shield.ConditionRed"]
when_omitted:
  kind: inherited
  note: "The [AudioVisual] Shield.ConditionRed value, then ConditionRed."
---

The shield's bar changes to its red frame and its idle animation to `IdleAnim.ConditionRed` at or below this fraction. See [Strength bar](/systems/shields/#strength-bar).
