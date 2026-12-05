---
key: AttachEffect.AttachTypes
scope: warheadtype
summary: "Phobos attached effect types the warhead puts on each object its projectile bursts on."
see_also: ["system:attached-effect-types", "AttachEffect.RemoveTypes"]
when_omitted:
  kind: value
  value: "none"
---

The effects go on before the burst's damage and critical hits. The projectile's firer is their invoker and the warhead their source. [Where effects come from](/systems/attached-effect-types/#where-effects-come-from) lists the objects a burst reaches.
