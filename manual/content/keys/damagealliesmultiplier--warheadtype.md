---
key: DamageAlliesMultiplier
scope: warheadtype
summary: "The multiplier for the damage to objects of houses allied with the firer."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`DamageAlliesMultiplier` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DamageAlliesMultiplier=0.5
```
