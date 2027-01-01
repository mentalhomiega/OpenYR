---
key: DamageEnemiesMultiplier.Berzerk
scope: global-rules
summary: "The multiplier for the damage to objects of other houses when the firer is berzerk."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "`DamageEnemiesMultiplier`"
---

`DamageEnemiesMultiplier.Berzerk` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[CombatDamage]
DamageEnemiesMultiplier.Berzerk=0.5
```
