---
key: AttachEffect.RequiredTypes
summary: "Phobos attached effect types that the weapon's target, or with CheckOnFirer its firer, must have for the weapon to fire."
see_also: ["system:attached-effect-types", "AttachEffect.DisallowedTypes", "AttachEffect.RequiredGroups"]
when_omitted:
  kind: value
  value: "none"
---

With [`AttachEffect.Required.Any`](/keys/attacheffect.required.any/), the default, every listed type must be working on the object; with `yes`, one is enough. A cumulative type counts when its number of working instances is within its entries of [`AttachEffect.RequiredMinCounts`](/keys/attacheffect.requiredmincounts/) and [`AttachEffect.RequiredMaxCounts`](/keys/attacheffect.requiredmaxcounts/). See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
