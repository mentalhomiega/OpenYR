---
key: Interceptor.ApplyFirepowerMult
scope: aircrafttype
summary: "With no, a shot at a projectile carries the weapon's plain Damage, without the firer's firepower bonuses."
see_also: ["system:interception"]
when_omitted:
  kind: inherited
  note: "[CombatDamage] Interceptor.ApplyFirepowerMult, which is yes by default."
---

An interceptor's shot at a projectile normally carries its damage with the firer's firepower bonuses, as any shot does. With `no` it carries the weapon's `Damage` alone, which is what an armored projectile loses. See [Hitting a projectile](/systems/interception/#hitting-a-projectile).
