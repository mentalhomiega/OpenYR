---
key: Degrade.Amount
summary: "Hitpoints this structure loses at each low-power wear step."
see_also: [Degrade.AmountConsumer, Degrade.AmountNormal, Degrade.Percentage, "system:low-power-degrade"]
when_omitted:
  kind: computed
  note: "`[General]` `Degrade.AmountNormal` for `Power` of 0 or more, else `Degrade.AmountConsumer`."
---

`Degrade.Amount` is an Ares key for a structure type: the hitpoints it loses every [`DamageDelay`](/keys/damagedelay/) of [low-power structure wear](/systems/low-power-degrade/), in place of [`Degrade.AmountNormal`](/keys/degrade.amountnormal/) or [`Degrade.AmountConsumer`](/keys/degrade.amountconsumer/). 0 spares it. The type can also write its own [`Degrade.Percentage`](/keys/degrade.percentage/#scope-buildingtype).

```ini title="rulesmd.ini"
[GAPILE] ; a BuildingType
Degrade.Amount=0
```
