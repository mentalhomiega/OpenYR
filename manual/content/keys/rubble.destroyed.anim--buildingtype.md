---
key: Rubble.Destroyed.Anim
scope: buildingtype
summary: "An animation played where a structure of this type stood when Rubble.Destroyed replaces or removes it."
see_also: ["Rubble.Destroyed", "Rubble.Destroyed.Remove"]
when_omitted:
  kind: value
  value: "none"
---

When a structure of this type is destroyed and it sets [`Rubble.Destroyed`](/keys/rubble.destroyed/#scope-buildingtype) or [`Rubble.Destroyed.Remove=yes`](/keys/rubble.destroyed.remove/#scope-buildingtype), the named animation plays once at the centre of the structure, as it leaves the map. It also plays when the `Rubble.Destroyed` type cannot be placed. A structure that sets neither key plays nothing. An Ares key.

```ini title="rulesmd.ini"
[MYBUNKER] ; example BuildingType
Rubble.Destroyed=MYBUNKERRUINS
Rubble.Destroyed.Anim=FIRE3
```
