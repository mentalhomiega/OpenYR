---
key: Interceptable.WeaponOverride
scope: bullettype
summary: "A weapon whose damage and warhead the projectile takes on when an interceptor hits it."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "none"
---

When an interceptor hits the projectile, it carries this weapon's `Damage`, `Warhead` and `Bright` from then on, unless the interceptor has an [`Interceptor.WeaponOverride`](/keys/interceptor.weaponoverride/) of its own. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
