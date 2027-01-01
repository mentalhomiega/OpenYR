---
key: DamageAlliesMultiplier
scope: global-rules
summary: "The multiplier for the damage to objects of houses allied with the firer."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "1.0"
---

`DamageAlliesMultiplier` is a Phobos key. A warhead can set its own value in its section.

```ini title="rulesmd.ini"
[CombatDamage]
DamageAlliesMultiplier=0.5
```
