---
key: AttachEffect.AttachTypes
scope: housetype
summary: "Phobos attached effect types every object of a house of this country gets on itself."
see_also: ["system:attached-effect-types", "AttachEffect.AttachOnOwnerChange"]
when_omitted:
  kind: value
  value: "none"
---

The effects are attached on each object's first frame in play, with the object as their invoker and source and its owner as their house. They take [`AttachEffect.Delays`](/keys/attacheffect.delays/#scope-housetype) and the other delay keys of the country as an object type's own effects do. A country based on another with `ParentCountry` does not take its list. See [Where effects come from](/systems/attached-effect-types/#where-effects-come-from).
