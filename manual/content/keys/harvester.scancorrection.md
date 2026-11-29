---
key: Harvester.ScanCorrection
summary: "How many cells nearer a new spot must be before this slave miner structure moves."
see_also: [SlaveMinerScanCorrection, Harvester.LongScan, "system:slave-miners"]
when_omitted:
  kind: computed
  note: "`[General]` `SlaveMinerScanCorrection`."
---

`Harvester.ScanCorrection` is an Ares key for a slave miner structure, a whole number of cells. When the ore near the deployed miner runs out, it finds the best new spot within its long scan; if that spot is this many cells or fewer from where it stands, it stays and lets its slaves out again instead of packing up. It replaces [`SlaveMinerScanCorrection`](/keys/slaveminerscancorrection--global-rules/) for this structure, and a value below 0 leaves the `[General]` distance in charge.

```ini title="rulesmd.ini"
[YAREFN] ; a BuildingType
Harvester.ScanCorrection=5
```
