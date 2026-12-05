---
key: Degrade.AmountNormal
summary: "Hitpoints a structure that needs no power loses at each low-power wear step."
see_also: [Degrade.AmountConsumer, Degrade.Enabled, "system:low-power-degrade"]
when_omitted:
  kind: value
  value: "0"
---

`Degrade.AmountNormal` in `[General]` is an Ares key for [low-power structure wear](/systems/low-power-degrade/): the hitpoints a structure with `Power` of 0 or more, such as a power plant, loses every [`DamageDelay`](/keys/damagedelay/) while its house is short of power. At 0 such structures do not wear down.

```ini title="rulesmd.ini"
[General]
Degrade.AmountNormal=1
```
