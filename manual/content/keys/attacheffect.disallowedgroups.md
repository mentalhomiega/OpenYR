---
key: AttachEffect.DisallowedGroups
summary: "Attached effect groups whose types keep the weapon from firing when its target, or with CheckOnFirer its firer, has them."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

The types in any of the groups are tested as [`AttachEffect.DisallowedTypes`](/keys/attacheffect.disallowedtypes/) tests its list, in the order the types are defined. See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
