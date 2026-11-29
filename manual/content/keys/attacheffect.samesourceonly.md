---
key: AttachEffect.SameSourceOnly
summary: "With yes, only effects that this firer attached with this weapon's warhead count for the weapon's effect tests."
see_also: ["system:attached-effect-types", "AttachEffect.IgnoreFromSameSource"]
when_omitted:
  kind: value
  value: "no"
---

The tests compare the effect's invoker with the firer and its source with the weapon's `Warhead`. See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
