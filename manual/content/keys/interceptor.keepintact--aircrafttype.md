---
key: Interceptor.KeepIntact
scope: aircrafttype
summary: "With yes, a projectile this interceptor hits keeps flying."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "no"
---

With `yes`, a hit never shoots the projectile down, even when it uses up an armored projectile's strength; the projectile flies on, with an [`Interceptor.WeaponOverride`](/keys/interceptor.weaponoverride/) still applied. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
