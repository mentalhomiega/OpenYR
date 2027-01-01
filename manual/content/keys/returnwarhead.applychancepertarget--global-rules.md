---
key: ReturnWarhead.ApplyChancePerTarget
scope: global-rules
summary: "Whether the chance of `ReturnWarhead` is rolled for each target."
see_also: [ReturnWarhead.Chance, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`ReturnWarhead.ApplyChancePerTarget` is a Phobos key. With `no` one roll counts for the whole burst.

```ini title="rulesmd.ini"
[CombatDamage]
ReturnWarhead.ApplyChancePerTarget=yes
```
