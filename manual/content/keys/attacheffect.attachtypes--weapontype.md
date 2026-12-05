---
key: AttachEffect.AttachTypes
scope: weapontype
summary: "Phobos attached effect types the weapon puts on the object it is fired at."
see_also: ["system:attached-effect-types", "AttachEffect.RemoveTypes"]
when_omitted:
  kind: value
  value: "none"
---

Each shot at an object attaches the effects, before the shot is fired, also for a weapon that fires no projectile. The firer is their invoker and the weapon's warhead their source. A shot at the ground attaches nothing. See [Where effects come from](/systems/attached-effect-types/#where-effects-come-from).
