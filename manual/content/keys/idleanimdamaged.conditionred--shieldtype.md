---
key: IdleAnimDamaged.ConditionRed
scope: shieldtype
summary: "The idle animation of a nearly broken shield on a damaged object."
see_also: ["system:shields"]
when_omitted:
  kind: inherited
  note: "IdleAnimDamaged.ConditionYellow, then IdleAnimDamaged."
---

Used in place of the `IdleAnim` entries while the object's health is at or below `ConditionYellow` and the shield is at or below its red threshold. See [Idle animation](/systems/shields/#idle-animation).
