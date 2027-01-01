---
key: FallingDownDamage
scope: technotype
summary: "What an object loses when it falls to the ground."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "1.0"
---

`FallingDownDamage` is a Phobos key. From 0 to 1 it is a share of its full strength, below zero a share of the strength it has left, above 1 a number of points. `[CombatDamage]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
FallingDownDamage=-0.5
```
