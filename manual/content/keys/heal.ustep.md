---
key: Heal.UStep
summary: "Hitpoints a vehicle mends a step on this tiberium."
see_also: [TiberiumHealEnabled, TiberiumHeal, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[General]` `URepairStep`, else `RepairStep`."
---

`Heal.UStep` is an Ares key for a tiberium type, used with [`TiberiumHealEnabled=yes`](/keys/tiberiumhealenabled/): the hitpoints a vehicle mends a step on this tiberium, in place of the Ares `[General]` `URepairStep`, which is itself `RepairStep` when unset. A value below 0 leaves the `[General]` value in charge.

```ini title="rulesmd.ini"
[Riparius] ; a tiberium type
Heal.UStep=15
```
