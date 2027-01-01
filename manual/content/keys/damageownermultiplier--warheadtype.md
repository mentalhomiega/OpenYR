---
key: DamageOwnerMultiplier
scope: warheadtype
summary: "The multiplier for the damage to objects of the same house as the firer."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`DamageOwnerMultiplier` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DamageOwnerMultiplier=0.5
```
