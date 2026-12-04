---
key: Rubble.Destroyed
scope: buildingtype
summary: "The structure type that takes this structure's place when it is destroyed."
see_also: ["Rubble.Destroyed.Owner", "Rubble.Destroyed.Strength", "Rubble.Destroyed.Remove", "Rubble.Destroyed.Anim", LeaveRubble, CrateBeneath]
when_omitted:
  kind: value
  value: "none"
---

When a structure of this type is destroyed, a structure of the named type is put on the same cells as soon as the destroyed one has left the map. It stands at once, with no buildup, and is an ordinary structure of its type that can be attacked and destroyed; its own `Rubble.Destroyed` applies when it is destroyed in turn. By default it belongs to the destroyed structure's owner and starts at full strength; [`Rubble.Destroyed.Owner`](/keys/rubble.destroyed.owner/#scope-buildingtype) and [`Rubble.Destroyed.Strength`](/keys/rubble.destroyed.strength/#scope-buildingtype) change both. An Ares key.

```ini title="rulesmd.ini"
[ATESLA] ; example BuildingType
Rubble.Destroyed=GAPILL
```

The destruction itself is unchanged: kill credit, survivors and explosions happen as for any destroyed structure, and the explosions can still damage the new structure.

The named type must have the same foundation: the same `Foundation` size, or the same custom foundation. For a type with another foundation nothing is put in place, and the debug log gets a `Rubble: ... whose foundation differs` line. A structure with `Rubble.Destroyed` or [`Rubble.Destroyed.Remove=yes`](/keys/rubble.destroyed.remove/#scope-buildingtype) leaves no [`LeaveRubble`](/keys/leaverubble/) ruins; a [`CrateBeneath`](/keys/cratebeneath/) crate is still placed.
