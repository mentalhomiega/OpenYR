---
key: Money.DrainAmount
scope: superweapontype
summary: "Pays or charges the house at intervals while a charge-draining weapon is on."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "0"
---

While a weapon with `UseChargeDrain=yes` is switched on, its owner is paid this amount each time `Money.DrainDelay` divides the weapon's remaining active time in frames. The payments are counted back from the end of the active period: none falls at the start or at the end, and the first comes after the active time modulo the delay. A negative amount is taken from the owner's credits. `Money.DrainDelay=` of 0 or less turns the payments off.

A house that cannot afford a negative payment pays nothing, and the weapon switches off at once. There is no key to keep it on: `Money.DrainStops` was removed. Its charge then starts again from empty, so the weapon is ready only after its full recharge time.

```ini title="rulesmd.ini"
[MyDrainer] ; example SuperWeaponType
UseChargeDrain=yes
Money.DrainAmount=-250
Money.DrainDelay=90
```
