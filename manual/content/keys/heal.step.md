---
key: Heal.Step
summary: "Hitpoints an aircraft mends a step on this tiberium."
see_also: [TiberiumHealEnabled, TiberiumHeal, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[General]` `RepairStep`."
---

`Heal.Step` is an Ares key for a tiberium type, used with [`TiberiumHealEnabled=yes`](/keys/tiberiumhealenabled/): the hitpoints an aircraft mends a step on this tiberium, in place of [`RepairStep`](/keys/repairstep/). A value below 0 leaves the `[General]` value in charge.

```ini title="rulesmd.ini"
[Riparius] ; a tiberium type
Heal.Step=10
```
