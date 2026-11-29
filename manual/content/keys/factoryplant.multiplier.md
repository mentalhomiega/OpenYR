---
key: FactoryPlant.Multiplier
summary: "How much of its owner's factory plant discount this type gets."
see_also: [FactoryPlant, UnitsCostBonus, Cost]
when_omitted:
  kind: value
  value: "1.0"
---

`FactoryPlant.Multiplier` scales the effect of the owner's [factory plants](/keys/factoryplant/) on this type's price. The combined factor of all the plants, such as `0.75` for a quarter off, becomes `1 - (1 - factor) × multiplier`: `1.0` keeps the discount, `0.5` halves it, so `0.75` becomes `0.875`, `0.0` cancels it and `-1.0` turns it into a surcharge of the same size. Values above `1.0` deepen the discount and can bring the price to nothing. The multiplier works on the plants together, not on each one. An Ares key.

```ini title="rulesmd.ini"
[MYTANK] ; a VehicleType
FactoryPlant.Multiplier=0.5
```
