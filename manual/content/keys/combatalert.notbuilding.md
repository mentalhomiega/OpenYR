---
key: CombatAlert.NotBuilding
summary: "With yes, a structure of this type can raise combat alerts even when structures are ignored."
when_omitted:
  kind: value
  value: "no, except yes for a structure that undeploys into a vehicle and covers one cell"
---

`CombatAlert.NotBuilding` is a Phobos key. It matters only while [`CombatAlert.IgnoreBuilding`](/keys/combatalert.ignorebuilding/) is `yes`. With `yes` the structure raises alerts; with `no` it never does, even when it is a vehicle structure.

```ini title="rulesmd.ini"
[MyVehicleBuilding] ; example BuildingType
CombatAlert.NotBuilding=yes
```
