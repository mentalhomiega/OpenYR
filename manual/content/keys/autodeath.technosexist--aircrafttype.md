---
key: AutoDeath.TechnosExist
scope: aircrafttype
summary: "Object types whose presence kills an object of this type."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "none"
---

`AutoDeath.TechnosExist` is a Phobos key. It lists object types. With [`AutoDeath.TechnosExist.Any=yes`](/keys/autodeath.technosexist.any/), the default, the object dies as soon as one of the listed types exists; with `no`, it dies when all of them do. A type exists when a house that [`AutoDeath.TechnosExist.Houses`](/keys/autodeath.technosexist.houses/) names owns an object of it on the map, or anywhere with [`AutoDeath.TechnosExist.AllowLimboed=yes`](/keys/autodeath.technosexist.allowlimboed/).
