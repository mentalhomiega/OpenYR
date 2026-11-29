---
key: ReflectDamage.UseInvokerAsOwner
summary: "With yes, reflected damage comes from the effect's invoker instead of the object."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

When the invoker is gone, or [`ReflectDamage.AffectsHouse`](/keys/reflectdamage.affectshouse/) refuses its owner, the damage comes from the invoker's house without a firer, if `AffectsHouse` allows that house. See [Reflected damage](/systems/attached-effect-types/#reflected-damage).
