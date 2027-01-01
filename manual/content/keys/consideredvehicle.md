---
key: ConsideredVehicle
summary: "Whether this structure is treated as a vehicle."
see_also: [UndeploysInto]
when_omitted:
  kind: value
  value: "yes for a structure of one cell with `UndeploysInto`, no for any other"
---

`ConsideredVehicle` is a Phobos key. Such a structure is selected together with units, does not count as a structure for the defeat of its owner, and is captured without a message.

```ini title="rulesmd.ini"
[MyTurret] ; example BuildingType
ConsideredVehicle=yes
```
