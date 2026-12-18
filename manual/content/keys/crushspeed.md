---
key: CrushSpeed
summary: "The fraction of its full speed an accelerating vehicle is held to while it crushes sandbags."
see_also: [Accelerates, Crusher, Crushable]
when_omitted:
  kind: value
  value: "1.0"
---

`CrushSpeed` is a key in `[CombatDamage]`. While a vehicle with [`Accelerates=yes`](/keys/accelerates/) drives over sandbags, its speed is held to this fraction of its full speed. The default, `1.0`, lets the vehicle cross at full speed, which is what real Yuri's Revenge and Mental Omega runs show for vehicles with `Accelerates=yes`. A smaller value, such as the `0.2` in the game's drive code, slows the vehicle to a crawl across the sandbag cell. A vehicle without `Accelerates=yes` is never slowed.

```ini title="rulesmd.ini"
[CombatDamage]
CrushSpeed=0.2
```
