---
key: PowersUp.Buildings
summary: "Lists the structures on which this upgrade can be placed."
see_also: [PowersUpBuilding, PowersUp.Owner]
when_omitted:
  kind: value
  value: "only the one of `PowersUpBuilding`"
---

`PowersUp.Buildings` is a Phobos key. The upgrade fits these structures and the one of `PowersUpBuilding`.

```ini title="rulesmd.ini"
[MyUpgrade] ; example BuildingType
PowersUp.Buildings=GAPOWR,GAAIRC
```
