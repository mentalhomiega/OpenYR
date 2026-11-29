---
key: AutoDeath.AllowLimboed
scope: aircrafttype
summary: "Whether this type's AutoDeath conditions are checked while an object is a passenger."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "the [CombatDamage] value"
---

`AutoDeath.AllowLimboed` is a Phobos key. With `yes`, a passenger whose AutoDeath condition is met is removed from its transport without a death, as [Automatic death](/systems/automatic-death/#passengers) describes. With `no`, its conditions are not checked while it is a passenger, and an owner change while it is a passenger does not mark it to die.

When the type leaves the key out, the [`[CombatDamage]` `AutoDeath.AllowLimboed`](/keys/autodeath.allowlimboed/#scope-global-rules) value applies.
