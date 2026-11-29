---
key: AttachEffect.AttachTypes
scope: aircrafttype
summary: "Phobos attached effect types every object of this type keeps on itself."
see_also: ["system:attached-effect-types", "AttachEffect.Delays", "AttachEffect.InitialDelays", "AttachEffect.RecreationDelays"]
when_omitted:
  kind: value
  value: "none"
---

The effects are attached on the object's first frame in play, with the object as their invoker. An effect that runs out waits its [`AttachEffect.Delays`](/keys/attacheffect.delays/) value and starts again. See [Where effects come from](/systems/attached-effect-types/#where-effects-come-from).
