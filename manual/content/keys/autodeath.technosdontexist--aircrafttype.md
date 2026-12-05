---
key: AutoDeath.TechnosDontExist
scope: aircrafttype
summary: "Object types whose absence kills an object of this type."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "none"
---

`AutoDeath.TechnosDontExist` is a Phobos key. It lists object types. With [`AutoDeath.TechnosDontExist.Any=no`](/keys/autodeath.technosdontexist.any/), the default, the object dies when none of the listed types exists; with `yes`, it dies as soon as one of them does not. A type exists when a house that [`AutoDeath.TechnosDontExist.Houses`](/keys/autodeath.technosdontexist.houses/) names owns an object of it on the map, or anywhere with [`AutoDeath.TechnosDontExist.AllowLimboed=yes`](/keys/autodeath.technosdontexist.allowlimboed/).

```ini title="rulesmd.ini"
[MyBeacon] ; example BuildingType
AutoDeath.Behavior=vanish
AutoDeath.TechnosDontExist=MYGENERATOR ; gone once its owner has no generator
```
