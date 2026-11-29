---
key: AttachEffect.DisallowedTypes
summary: "Phobos attached effect types that keep the weapon from firing when its target, or with CheckOnFirer its firer, has them."
see_also: ["system:attached-effect-types", "AttachEffect.RequiredTypes", "AttachEffect.DisallowedGroups"]
when_omitted:
  kind: value
  value: "none"
---

With [`AttachEffect.Disallowed.Any`](/keys/attacheffect.disallowed.any/), the default, any one working listed type stops the weapon; with `no`, only every type together does. A cumulative type counts when its number of working instances is within its entries of [`AttachEffect.DisallowedMinCounts`](/keys/attacheffect.disallowedmincounts/) and [`AttachEffect.DisallowedMaxCounts`](/keys/attacheffect.disallowedmaxcounts/). See [Weapon requirements](/systems/attached-effect-types/#weapon-requirements).
