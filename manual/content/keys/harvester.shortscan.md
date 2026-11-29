---
key: Harvester.ShortScan
summary: "How far in cells this ore gatherer looks for more ore close by."
see_also: [TiberiumShortScan, SlaveMinerShortScan, SlaveMinerSlaveScan, Harvester.LongScan, "system:slave-miners"]
when_omitted:
  kind: computed
  note: "`[General]` `TiberiumShortScan` for a harvester, `SlaveMinerShortScan` for a slave miner and `SlaveMinerSlaveScan` for a slave."
---

`Harvester.ShortScan` is an Ares key, a whole number of cells. A harvester whose cell runs dry looks this far for the next one, in place of [`TiberiumShortScan`](/keys/tiberiumshortscan/). A slave miner uses it in place of [`SlaveMinerShortScan`](/keys/slaveminershortscan--global-rules/) to decide whether ore is near enough to let its slaves out, and a slave in place of [`SlaveMinerSlaveScan`](/keys/slaveminerslavescan--global-rules/) when it looks for ore to pick. A value below 0 leaves the `[General]` distance in charge.

```ini title="rulesmd.ini"
[SLAV] ; an InfantryType
Harvester.ShortScan=8
```
