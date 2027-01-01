---
key: ElectricAssaultLevel
summary: "The charge that a weapon with this warhead adds to the structure it overpowers."
see_also: [ElectricAssault, Overpower.ChargeWeapon]
when_omitted:
  kind: value
  value: "1"
---

`ElectricAssaultLevel` is a Phobos key. The key needs `ElectricAssault=yes`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ElectricAssaultLevel=2
```
