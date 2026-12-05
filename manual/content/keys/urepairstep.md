---
key: URepairStep
summary: "Hitpoints a vehicle mends a step on Ares tiberium healing."
see_also: [Heal.UStep, RepairStep, TiberiumHealEnabled]
when_omitted:
  kind: computed
  note: "`RepairStep`."
---

`URepairStep` in `[General]` is an Ares key: the hitpoints a vehicle mends at each step of [tiberium healing](/keys/tiberiumhealenabled/), unless the tiberium type sets its own [`Heal.UStep`](/keys/heal.ustep/). A value below 0 leaves [`RepairStep`](/keys/repairstep/) in charge. It does not change repairs at a service depot.

```ini title="rulesmd.ini"
[General]
URepairStep=10
```
