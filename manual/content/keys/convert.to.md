---
key: Convert.To
summary: "The type that this superweapon turns units on the map into."
see_also: [Convert.From, Convert.AffectsHouse]
when_omitted:
  kind: value
  value: "nothing is converted"
---

`Convert.To` is a Phobos key. [`Convert.From`](/keys/convert.from/) names the units and [`Convert.AffectsHouse`](/keys/convert.affectshouse/) their owners. A unit can only become a type of its own kind: a vehicle a vehicle, a soldier a soldier, an aircraft an aircraft. It keeps its place, its owner and its share of health.

More conversions go into numbered keys from 0 on, such as `Convert0.From`, `Convert0.To` and `Convert0.AffectsHouse`. Each pair of `From` and `To` is carried out in turn.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Convert.To=E2
Convert.From=E1
```
