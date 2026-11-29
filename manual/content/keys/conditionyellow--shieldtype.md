---
key: ConditionYellow
scope: shieldtype
label: Shield yellow threshold
summary: "The fraction of its Strength at or below which the shield counts as yellow."
see_also: ["system:shields", "Shield.ConditionYellow"]
when_omitted:
  kind: inherited
  note: "The [AudioVisual] Shield.ConditionYellow value, then ConditionYellow."
---

The shield's bar changes to its yellow frame and its idle animation to `IdleAnim.ConditionYellow` at or below this fraction. See [Strength bar](/systems/shields/#strength-bar).
