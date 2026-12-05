---
key: Interceptor.WeaponOverride
scope: aircrafttype
summary: "A weapon whose damage and warhead a projectile this interceptor hits takes on."
see_also: ["system:interception", "Interceptor.WeaponReplaceProjectile", "Interceptor.WeaponCumulativeDamage"]
when_omitted:
  kind: inherited
  note: "The projectile's Interceptable.WeaponOverride."
---

A projectile this interceptor hits carries this weapon's `Damage`, `Warhead` and `Bright` from then on, so its burst, whether it is shot down or flies on, is this weapon's. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
