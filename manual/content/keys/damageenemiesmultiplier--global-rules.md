---
key: DamageEnemiesMultiplier
scope: global-rules
summary: "The multiplier for the damage to objects of other houses."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "1.0"
---

`DamageEnemiesMultiplier` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[CombatDamage]
DamageEnemiesMultiplier=0.5
```
