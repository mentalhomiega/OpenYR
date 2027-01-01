---
key: DamageEnemiesMultiplier.Berzerk
scope: warheadtype
summary: "The multiplier for the damage to objects of other houses when the firer is berzerk."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`DamageEnemiesMultiplier.Berzerk` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DamageEnemiesMultiplier.Berzerk=0.5
```
