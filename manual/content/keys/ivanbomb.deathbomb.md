---
key: IvanBomb.DeathBomb
summary: "With yes, a bomb this weapon plants on an enemy is a death bomb, which has no timer."
see_also: [IvanBomb, "system:ivan-bombs", IvanBomb.DeathBombOnAllies, IvanBomb.Delay]
when_omitted:
  kind: value
  value: "no"
---

`IvanBomb.DeathBomb` is an Ares key for a weapon with an [`IvanBomb=yes`](/keys/ivanbomb/) warhead. With `IvanBomb.DeathBomb=yes`, a bomb the weapon plants on an object of a house that is not the planter's ally is a [death bomb](/systems/ivan-bombs/#death-bombs): it never goes off on its own, only when its object is destroyed or when it is set off by hand. A bomb the weapon plants on the planter's own or an allied object stays a time bomb unless the weapon also has [`IvanBomb.DeathBombOnAllies=yes`](/keys/ivanbomb.deathbombonallies/).

```ini title="rulesmd.ini"
[MyBombWeapon] ; example WeaponType
Warhead=MyIvanBombWH
IvanBomb.DeathBomb=yes
```
