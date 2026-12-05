---
key: IvanBomb.DeathBombOnAllies
summary: "With yes, a bomb this weapon plants on its own side or an ally is a death bomb, which has no timer."
see_also: [IvanBomb.DeathBomb, IvanBomb, "system:ivan-bombs"]
when_omitted:
  kind: value
  value: "no"
---

`IvanBomb.DeathBombOnAllies` is an Ares key for a weapon with an [`IvanBomb=yes`](/keys/ivanbomb/) warhead. With `IvanBomb.DeathBombOnAllies=yes`, a bomb the weapon plants on an object of the planter's own house or an allied house is a [death bomb](/systems/ivan-bombs/#death-bombs), which goes off only when its object is destroyed or when it is set off by hand. [`IvanBomb.DeathBomb`](/keys/ivanbomb.deathbomb/) decides the same for bombs on other houses' objects.

```ini title="rulesmd.ini"
[MyCowBomber] ; example WeaponType
Warhead=MyIvanBombWH
IvanBomb.DeathBombOnAllies=yes
```
