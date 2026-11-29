---
key: ReflectDamage.AffectsHouse
summary: "The attacking houses whose damage the effect reflects, judged from the house the reflected damage comes from."
see_also: ["system:attached-effect-types", "ReflectDamage.AffectsHouses"]
when_omitted:
  kind: value
  value: "all"
---

The reflected damage comes from the object's owner, or with [`ReflectDamage.UseInvokerAsOwner`](/keys/reflectdamage.useinvokerasowner/) from the invoker's. Takes the values of other Phobos `AffectsHouse` keys, such as `owner`, `allies` and `enemies`. See [Reflected damage](/systems/attached-effect-types/#reflected-damage).
