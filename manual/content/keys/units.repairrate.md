---
key: Units.RepairRate
summary: "The minutes between two repair steps of this service depot, hospital or reloading pad."
see_also: [Units.RepairStep, Units.RepairPercent]
when_omitted:
  kind: value
  value: "`URepairRate`, `IRepairRate` or `ReloadRate`"
---

`Units.RepairRate` is a Phobos key. A negative value stops a reloading pad from repairing aircraft.

```ini title="rulesmd.ini"
[GADEPT]
Units.RepairRate=.01
```
