---
key: Overpower.ChargeWeapon
summary: "The charge at which this structure fires its second weapon."
see_also: [Overpower.KeepOnline, Overpowerable]
when_omitted:
  kind: value
  value: "1"
---

`Overpower.ChargeWeapon` is a Phobos key. Without power it also needs the charge of [`Overpower.KeepOnline`](/keys/overpower.keeponline/). With a negative value, the structure never changes its weapon.

```ini title="rulesmd.ini"
[TESLA]
Overpower.ChargeWeapon=2
```
