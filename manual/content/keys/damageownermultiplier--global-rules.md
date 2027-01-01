---
key: DamageOwnerMultiplier
scope: global-rules
summary: "The multiplier for the damage to objects of the same house as the firer."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "1.0"
---

`DamageOwnerMultiplier` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[CombatDamage]
DamageOwnerMultiplier=0.5
```
