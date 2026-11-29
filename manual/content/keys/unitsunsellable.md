---
key: UnitsUnsellable
summary: "With yes, vehicles and aircraft cannot be sold at UnitSell docks unless their type sets Unsellable=no."
see_also: [Unsellable, UnitSell]
when_omitted:
  kind: value
  value: "no"
---

`UnitsUnsellable` goes in `[General]` and is the default of [`Unsellable`](/keys/unsellable/#scope-unittype) for every vehicle and aircraft type. Structures are not affected. An Ares key.

```ini title="rulesmd.ini"
[General]
UnitsUnsellable=yes

[MYTANK] ; a VehicleType that can still be sold
Unsellable=no
```
