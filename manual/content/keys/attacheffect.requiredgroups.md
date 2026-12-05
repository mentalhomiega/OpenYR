---
key: AttachEffect.RequiredGroups
summary: "Attached effect groups whose types the weapon's target, or with CheckOnFirer its firer, must have for the weapon to fire."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "none"
---

The types in any of the groups are tested as [`AttachEffect.RequiredTypes`](/keys/attacheffect.requiredtypes/) tests its list, in the order the types are defined. With `Required.Any=no`, the default, a list of groups that no type belongs to is met. See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
