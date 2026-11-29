---
key: IonCannon.Warhead
summary: "The warhead that deals the damage of the ion cannon blast this warhead sets off."
see_also: [IonCannon, IonCannonWarhead, IonCannon.Damage]
when_omitted:
  kind: computed
  note: '`[CombatDamage]` `IonCannonWarhead`.'
---

`IonCannon.Warhead` is an Ares key for a warhead with [`IonCannon=yes`](/keys/ioncannon/). The blast the warhead sets off deals its damage through this warhead in place of [`IonCannonWarhead`](/keys/ioncannonwarhead/). Write `none` for a blast that deals no damage and makes no flash; its animations and shockwave still play. A blast warhead that itself has `IonCannon=yes` sets off no further blast.

```ini title="rulesmd.ini"
[MyIonShellWH] ; example WarheadType
IonCannon=yes
IonCannon.Warhead=MyIonDamageWH
```
