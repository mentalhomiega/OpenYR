---
key: IdleAnimDamaged
scope: shieldtype
label: Shield damaged idle animation
summary: "The idle animation used in place of IdleAnim while the object’s own health is at or below ConditionYellow."
see_also: ["system:shields", "IdleAnim"]
when_omitted:
  kind: inherited
  note: "IdleAnim."
---

Has its own yellow and red entries, which follow the shield's condition, and falls back to the matching `IdleAnim` entries when it names nothing. See [Idle animation](/systems/shields/#idle-animation).
