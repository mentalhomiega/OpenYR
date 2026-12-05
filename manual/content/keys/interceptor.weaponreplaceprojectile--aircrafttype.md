---
key: Interceptor.WeaponReplaceProjectile
scope: aircrafttype
summary: "With yes, the override weapon's projectile and speed replace the hit projectile's."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "no"
---

With `yes`, a hit projectile also becomes the projectile of the [`Interceptor.WeaponOverride`](/keys/interceptor.weaponoverride/) weapon, at that weapon's `Speed`. An interceptor that targets it stops when the new projectile is not one it can shoot at. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
