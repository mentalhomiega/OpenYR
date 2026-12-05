---
key: DockUnloadCell
summary: The foundation cell where a harvester stops before it unloads at this refinery.
see_also: [DockUnload, DockUnloadFacing, "system:tiberium"]
when_omitted:
  kind: computed
  note: The last foundation column, in the middle row, which is 3,1 for a 4 by 3 foundation.
---

`DockUnloadCell` is an Ares key in the structure's art section. It gives two numbers, the column and the row of the foundation counted from its north corner, both from `0`. A [`DockUnload=yes`](/keys/dockunload/) structure sends a docking harvester to that cell, where the harvester turns and unloads, as [Unloading](/systems/tiberium/#unloading) describes. The cell must be one a vehicle can drive on. A weed refinery ignores the key.

```ini title="artmd.ini"
[GAREFN] ; example building art
DockUnloadCell=3,2 ; one cell south of the stock unload cell
```
