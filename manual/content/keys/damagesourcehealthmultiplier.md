---
key: DamageSourceHealthMultiplier
summary: "How much the strength the firer has left adds to the damage."
see_also: [DamageTargetHealthMultiplier, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "0"
---

`DamageSourceHealthMultiplier` is a Phobos key. With `0.5` a firer at full strength does half as much damage again, and one at half strength a quarter.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DamageSourceHealthMultiplier=0.5
```
