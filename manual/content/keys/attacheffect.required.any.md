---
key: AttachEffect.Required.Any
summary: "With yes, one of the weapon's required effect types is enough; with no, it needs them all."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

It applies to [`AttachEffect.RequiredTypes`](/keys/attacheffect.requiredtypes/) and to the types of [`AttachEffect.RequiredGroups`](/keys/attacheffect.requiredgroups/), which are tested apart, so with `yes` the weapon needs one type from each key it sets. See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
