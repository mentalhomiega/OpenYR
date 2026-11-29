---
key: IdleAnimDamaged
scope: buildingtype
label: Structure damaged idle animation
summary: The animation the idle slot runs while the structure is damaged.
see_also: ["IdleAnim", "ConditionYellow"]
when_omitted:
  kind: inherited
  note: The animation IdleAnim names.
---

`IdleAnimDamaged=` names the animation that the idle slot runs in place of [`IdleAnim`](/keys/idleanim/) while the structure's health is at or below [`ConditionYellow`](/keys/conditionyellow/). [The damaged form](/systems/building-animations/#the-damaged-form) covers when the structure switches between the two forms.
