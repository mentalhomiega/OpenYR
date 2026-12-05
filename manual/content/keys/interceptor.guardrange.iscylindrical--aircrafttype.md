---
key: Interceptor.GuardRange.IsCylindrical
scope: aircrafttype
summary: "With yes, the interceptor's guard ranges ignore how high a projectile is."
see_also: ["system:interception"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Interceptor.GuardRange.IsCylindrical, which is no by default."
---

With `yes`, the guard range and minimum guard range are measured across the ground only, so a projectile high above the interceptor is as near as one at its height. See [Choosing a projectile](/systems/interception/#choosing-a-projectile).
