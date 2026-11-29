---
key: Interceptable
scope: bullettype
summary: "With yes, interceptors can shoot at this projectile."
see_also: ["system:interception", "Interceptor", "ProjectileInterceptable"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] ProjectileInterceptable, which is no by default."
---

`Interceptable` is a Phobos key. [`Interceptor=yes`](/keys/interceptor/) objects shoot at an `Interceptable=yes` projectile in their guard range. The projectile's `Armor` and `Strength` decide how many hits it takes. See [Projectile interception](/systems/interception/).
