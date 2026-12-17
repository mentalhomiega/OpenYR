---
key: CrushSpeed
summary: "The fraction of its full speed an accelerating vehicle is held to while it crushes sandbags."
see_also: [Accelerates, Crusher, Crushable]
when_omitted:
  kind: value
  value: "0.2"
---

`CrushSpeed` is a key in `[CombatDamage]`. While a vehicle with [`Accelerates=yes`](/keys/accelerates/) drives over sandbags, its speed is held to this fraction of its full speed. The default of `0.2` is the value Yuri's Revenge uses, and it slows the vehicle to a crawl across the sandbag cell. `1.0` lets it cross at full speed. A vehicle without `Accelerates=yes`, which includes every vehicle in the stock rules, is not slowed.

```ini title="rulesmd.ini"
[CombatDamage]
CrushSpeed=1.0
```
