---
key: Interceptor.WeaponCumulativeDamage
scope: aircrafttype
summary: "With yes, the override weapon's damage is added to the hit projectile's own."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "no"
---

With `yes`, a projectile hit by this interceptor keeps its own damage and adds the [`Interceptor.WeaponOverride`](/keys/interceptor.weaponoverride/) weapon's `Damage` to it, instead of carrying that damage alone. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
