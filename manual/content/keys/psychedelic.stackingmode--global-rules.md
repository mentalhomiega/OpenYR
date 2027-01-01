---
key: Psychedelic.StackingMode
scope: global-rules
summary: "How a hit changes the time a target is still berzerk."
see_also: [Psychedelic, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`override`"
---

`Psychedelic.StackingMode` is a Phobos key. `override` sets the new time, `add` adds it, `max` keeps the longer and `min` the shorter of the two.

```ini title="rulesmd.ini"
[CombatDamage]
Psychedelic.StackingMode=add
```
