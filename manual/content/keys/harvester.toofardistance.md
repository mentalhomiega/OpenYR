---
key: Harvester.TooFarDistance
summary: "The distance in cells within which this harvester reserves a free refinery."
see_also: [HarvesterTooFarDistance, ChronoHarvTooFarDistance, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[General]` `ChronoHarvTooFarDistance` for a `Teleporter=yes` harvester, `HarvesterTooFarDistance` for any other."
---

`Harvester.TooFarDistance` is an Ares key for a vehicle type with `Harvester=yes`, a whole number of cells. A full harvester reserves a free refinery only when it is within this distance, measured to the centre of the refinery; otherwise it drives toward the nearest refinery and waits there. It replaces [`HarvesterTooFarDistance`](/keys/harvestertoofardistance/), or [`ChronoHarvTooFarDistance`](/keys/chronoharvtoofardistance/) for a harvester that teleports home, and a value below 0 leaves the `[General]` distance in charge.

```ini title="rulesmd.ini"
[HARV] ; a VehicleType
Harvester.TooFarDistance=12
```
