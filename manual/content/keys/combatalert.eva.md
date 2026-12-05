---
key: CombatAlert.EVA
summary: "The EVA line a combat alert speaks for this type."
when_omitted:
  kind: value
  value: "EVA_UnitsInCombat"
---

`CombatAlert.EVA` is a Phobos key. A combat alert speaks it when no voice played and [`CombatAlert.UseEVA`](/keys/combatalert.useeva/) allows it.

```ini title="rulesmd.ini"
[MyTank] ; example VehicleType
CombatAlert.EVA=EVA_UnitUnderAttack
```
