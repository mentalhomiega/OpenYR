---
key: Money.DrainDelay
scope: superweapontype
summary: "Sets how often, in frames of remaining active time, a charge-draining weapon pays its owner."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "0"
---

While a weapon with `UseChargeDrain=yes` is switched on, its owner is paid [`Money.DrainAmount`](/keys/money.drainamount--superweapontype/) whenever the weapon's remaining active time, in frames, is a multiple of this delay and above zero. The count runs back from the end of the active period, as the amount's page describes. A delay of 0 or less turns the payments off.

```ini title="rulesmd.ini"
[MyDrainer] ; example SuperWeaponType
UseChargeDrain=yes
Money.DrainAmount=-250
Money.DrainDelay=90
```

See [Superweapons](/systems/superweapons/#charge-draining-weapons).
