---
key: Temporal.ApplyMultiplier
scope: warheadtype
summary: "Whether the firepower of the firer and the armor bonuses of the target change the speed of the warp."
see_also: [Temporal.ApplyVersus, Temporal, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`Temporal.ApplyMultiplier` is a Phobos key.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
Temporal.ApplyMultiplier=yes
```
