---
key: Rubble.Destroyed.Owner
scope: buildingtype
summary: "The house that owns the structure Rubble.Destroyed puts in this structure's place."
see_also: ["Rubble.Destroyed", "Rubble.Destroyed.Strength"]
when_omitted:
  kind: value
  value: "default"
---

The value is `default`, `civilian`, `special` or `neutral`. `default` gives the new structure to the destroyed structure's owner. `civilian` gives it to the first house of the `Civilian` side, which is `Neutral` in the stock rules. `special` and `neutral` give it to the house of the country with that name. When the game has no such house, the destroyed structure's owner keeps it. Any other value leaves the setting as it was. An Ares key.

```ini title="rulesmd.ini"
[MYBUNKER] ; example BuildingType
Rubble.Destroyed=MYBUNKERRUINS
Rubble.Destroyed.Owner=neutral
```
