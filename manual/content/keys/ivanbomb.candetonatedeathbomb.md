---
key: IvanBomb.CanDetonateDeathBomb
summary: "Whether the player can set off a death bomb this weapon plants by hand."
see_also: [CanDetonateDeathBomb, IvanBomb.DeathBomb, "system:ivan-bombs"]
when_omitted:
  kind: context-dependent
  note: "`CanDetonateDeathBomb` from `[CombatDamage]`."
---

`IvanBomb.CanDetonateDeathBomb` is an Ares key. It applies to the [death bombs](/systems/ivan-bombs/#death-bombs) the weapon plants, which the player sets off as [`CanDetonateDeathBomb`](/keys/candetonatedeathbomb/) describes. A weapon that does not write the key plants death bombs that follow `CanDetonateDeathBomb`. Time bombs from the same weapon follow [`IvanBomb.CanDetonateTimeBomb`](/keys/ivanbomb.candetonatetimebomb/) instead.

```ini title="rulesmd.ini"
[MyBombWeapon] ; example WeaponType
Warhead=MyIvanBombWH
IvanBomb.DeathBomb=yes
IvanBomb.CanDetonateDeathBomb=yes
```
