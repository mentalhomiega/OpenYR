---
key: ReflectDamage
summary: "With yes, damage the object takes while the effect works is dealt back to the object that dealt it."
see_also: ["system:attached-effect-types"]
when_omitted:
  kind: value
  value: "no"
---

Each damaging hit from an object is reflected once for each working effect with this key, using the damage left after the object's armor and multipliers. Healing and hits with no attacking object are not reflected. See [Reflected damage](/systems/attached-effect-types/#reflected-damage).
