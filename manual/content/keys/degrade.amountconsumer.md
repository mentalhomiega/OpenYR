---
key: Degrade.AmountConsumer
summary: "Hitpoints a structure that needs power loses at each low-power wear step."
see_also: [Degrade.AmountNormal, Degrade.Enabled, "system:low-power-degrade"]
when_omitted:
  kind: value
  value: "1"
---

`Degrade.AmountConsumer` in `[General]` is an Ares key for [low-power structure wear](/systems/low-power-degrade/): the hitpoints a structure with a negative `Power` loses every [`DamageDelay`](/keys/damagedelay/) while its house is short of power.

```ini title="rulesmd.ini"
[General]
Degrade.AmountConsumer=5
```
