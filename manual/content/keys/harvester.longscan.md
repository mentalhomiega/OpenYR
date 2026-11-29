---
key: Harvester.LongScan
summary: "How far in cells this ore gatherer looks for a new ore field."
see_also: [TiberiumLongScan, SlaveMinerLongScan, Harvester.ShortScan, "system:slave-miners"]
when_omitted:
  kind: computed
  note: "`[General]` `TiberiumLongScan` for a harvester, `SlaveMinerLongScan` for a slave miner."
---

`Harvester.LongScan` is an Ares key, a whole number of cells. A harvester that has no ore field in sight, or comes back from its refinery, looks this far for one, in place of [`TiberiumLongScan`](/keys/tiberiumlongscan/). A slave miner uses it in place of [`SlaveMinerLongScan`](/keys/slaveminerlongscan--global-rules/) when it looks for a new field to deploy beside; the vehicle and the structure each read their own type's key. A value below 0 leaves the `[General]` distance in charge.

```ini title="rulesmd.ini"
[SMIN] ; a VehicleType
Harvester.LongScan=40
```
