---
key: GapGenerator
summary: "Makes a structure shroud the ground around it for players who are not its owner's allies."
see_also: [GapRadiusInCells, SpySat, "system:map-visibility"]
when_omitted:
  kind: value
  value: "no"
---

While a `GapGenerator=yes` structure works, the ground around it stays shrouded for every human player who is neither its owner nor an ally of its owner, except where that player's units have it in sight. It closes again after they leave. [Gap generators](/systems/map-visibility/#gap-generators) gives the conditions.

The key is read on every object type, but only a structure shrouds the ground. A vehicle, soldier or aircraft with `GapGenerator=yes` has no effect.

```ini title="rulesmd.ini"
[MYGAP] ; example BuildingType
GapGenerator=yes
GapRadiusInCells=10
```
