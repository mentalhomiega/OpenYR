---
key: AutoDeath.TechnosExist.Houses
scope: aircrafttype
summary: "Whose objects count for AutoDeath.TechnosExist, as seen from the object's owner."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "owner"
---

`AutoDeath.TechnosExist.Houses` is a Phobos key. It takes the house names of [`CanTargetHouses`](/keys/cantargethouses/), judged from the object's owner. A type exists when any house the list allows owns an object of it.

```ini title="rulesmd.ini"
[MyScout] ; example InfantryType
AutoDeath.Behavior=kill
AutoDeath.TechnosExist=MYSUPERWEAPONBUILDING
AutoDeath.TechnosExist.Houses=enemies ; dies once an enemy builds it
```
