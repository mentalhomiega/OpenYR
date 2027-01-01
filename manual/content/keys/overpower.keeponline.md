---
key: Overpower.KeepOnline
summary: "The charge that keeps this structure working without power."
see_also: [Overpower.ChargeWeapon, Overpowerable]
when_omitted:
  kind: value
  value: "2"
---

`Overpower.KeepOnline` is a Phobos key. Warheads with `ElectricAssault=yes` add to the charge by [`ElectricAssaultLevel`](/keys/electricassaultlevel/). With a negative value, no charge keeps it working.

```ini title="rulesmd.ini"
[TESLA]
Overpower.KeepOnline=1
```
