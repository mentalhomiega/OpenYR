---
key: DockUnloadFacing
summary: The facing a harvester turns to as it unloads at this refinery.
see_also: [DockUnload, DockUnloadCell, "system:tiberium"]
when_omitted:
  kind: value
  value: East
---

`DockUnloadFacing` is an Ares key in the structure's art section, on a scale from `0` to `31` where `8` is east, `16` south and `24` west; only the lowest five bits of a larger number count. A harvester docked at the structure turns to this facing before it unloads, as [Unloading](/systems/tiberium/#unloading) describes. A weed refinery ignores the key, and a value below `0` leaves east.
