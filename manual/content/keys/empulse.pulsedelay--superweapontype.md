---
key: EMPulse.PulseDelay
scope: superweapontype
summary: "Sets how many frames a cannon waits before it fires."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "32"
---

The wait starts once the cannon faces the target and its [charge animation](/keys/empulse.pulseball/) starts. A value below 1 waits one frame.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
EMPulse.PulseDelay=32
```
