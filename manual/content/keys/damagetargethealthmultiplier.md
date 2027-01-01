---
key: DamageTargetHealthMultiplier
summary: "How much the strength the target has left adds to the damage."
see_also: [DamageSourceHealthMultiplier, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "0"
---

`DamageTargetHealthMultiplier` is a Phobos key. With `0.5` a target at full strength takes half as much damage again, and one at half strength a quarter.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DamageTargetHealthMultiplier=0.5
```
