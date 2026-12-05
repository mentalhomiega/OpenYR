---
key: ProjectileInterceptable
scope: global-rules
summary: "Whether interceptors can shoot at projectiles that do not say."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "no"
---

This Phobos key in `[CombatDamage]` is the value [`Interceptable`](/keys/interceptable/) takes on a projectile that does not set it. With `yes`, every such projectile can be shot down.
