---
key: IonCannon.Damage
summary: "The damage of the ion cannon blast this warhead sets off."
see_also: [IonCannon, IonCannonDamage, IonCannon.Warhead]
when_omitted:
  kind: computed
  note: '`[CombatDamage]` `IonCannonDamage`.'
---

`IonCannon.Damage` is an Ares key for a warhead with [`IonCannon=yes`](/keys/ioncannon/). The blast the warhead sets off deals this damage through its blast warhead in place of [`IonCannonDamage`](/keys/ioncannondamage/). The warhead's own damage is not changed.

```ini title="rulesmd.ini"
[MyIonShellWH] ; example WarheadType
IonCannon=yes
IonCannon.Damage=200
```
