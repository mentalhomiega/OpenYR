---
key: Degrade.Enabled
summary: "Lets a house short of power slowly lose strength on its structures."
see_also: [DamageDelay, C4Warhead, "system:low-power-degrade"]
when_omitted:
  kind: value
  value: "no"
---

`Degrade.Enabled` in `[General]` is an Ares key. With yes, every [`DamageDelay`](/keys/damagedelay/) minutes each structure of a house whose power output is below its drain takes a little damage, until it reaches its degrade level, as [low-power structure wear](/systems/low-power-degrade/) describes.

```ini title="rulesmd.ini"
[General]
Degrade.Enabled=yes
```
