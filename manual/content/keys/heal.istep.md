---
key: Heal.IStep
summary: "Hitpoints an infantryman mends a step on this tiberium."
see_also: [TiberiumHealEnabled, TiberiumHeal, "system:tiberium"]
when_omitted:
  kind: computed
  note: "`[General]` `IRepairStep`."
---

`Heal.IStep` is an Ares key for a tiberium type, used with [`TiberiumHealEnabled=yes`](/keys/tiberiumhealenabled/): the hitpoints an infantryman mends a step on this tiberium, in place of [`IRepairStep`](/keys/irepairstep/). A value below 0 leaves the `[General]` value in charge.

```ini title="rulesmd.ini"
[Riparius] ; a tiberium type
Heal.IStep=5
```
