---
key: ApplyArmorMult
scope: shieldtype
summary: "With yes, the shield's damage is divided by its object's armor multipliers."
see_also: ["system:shields", "ShieldApplyArmorMult"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] ShieldApplyArmorMult, which is no by default."
---

With `ApplyArmorMult=yes`, a hit on the shield is divided by the object's armor multipliers before the shield armor applies: its country's armor bonus for its kind, its `ArmorBias`, its attached effects and its veteran armor. Without it the shield ignores them. See [Taking hits](/systems/shields/#taking-hits).
