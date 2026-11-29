---
key: Interceptor.Weapon
scope: aircrafttype
summary: "The weapon slot, 0 for the primary and 1 for the secondary, the interceptor shoots projectiles with."
see_also: ["system:interception"]
when_omitted:
  kind: value
  value: "0"
---

An interceptor fires this weapon at a projectile whatever its other weapon choice rules say, and judges a projectile's armor by this weapon's warhead when it looks for one. Give its projectile `AA=yes` to reach projectiles high in the air. See [Choosing a projectile](/systems/interception/#choosing-a-projectile).
