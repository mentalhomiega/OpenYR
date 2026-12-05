---
key: AutoDeath.OnAmmoDepletion
scope: aircrafttype
summary: "With yes, an object dies when its ammunition runs out."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "no"
---

`AutoDeath.OnAmmoDepletion` is a Phobos key. With `yes`, an object whose type has an [`Ammo`](/keys/ammo/) above `0` dies, as [`AutoDeath.Behavior`](/keys/autodeath.behavior/) sets, on the first check after its ammunition reaches `0`. A type without limited ammunition never meets the condition.
