---
key: AutoDeath.TechnosDontExist.Houses
scope: aircrafttype
summary: "Whose objects count for AutoDeath.TechnosDontExist, as seen from the object's owner."
see_also: ["system:automatic-death"]
when_omitted:
  kind: value
  value: "owner"
---

`AutoDeath.TechnosDontExist.Houses` is a Phobos key. It takes the house names of [`CanTargetHouses`](/keys/cantargethouses/), judged from the object's owner: `owner` counts only the owner's objects, `enemies` only those of houses that are not its allies, and so on. A type exists when any house the list allows owns an object of it.
