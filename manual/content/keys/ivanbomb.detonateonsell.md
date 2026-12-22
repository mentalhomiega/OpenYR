---
key: IvanBomb.DetonateOnSell
summary: "Whether a bomb this weapon plants goes off when the structure carrying it is sold."
see_also: [IvanBomb, "system:ivan-bombs"]
when_omitted:
  kind: value
  value: "no, so selling the structure removes the bomb; yes in Ares rules"
---

With `yes`, the bomb goes off as the sale of the structure starts, with its own damage and warhead, and the structure is then sold if it is still standing. With `no`, selling the structure removes the bomb without an explosion. A weapon that does not write the key acts as `yes` in Ares rules, which declare [armor types](/systems/armor-types/), and as `no` otherwise. In Ares rules a structure that packs up into its vehicle keeps the bomb, which [moves to the vehicle](/systems/ivan-bombs/#going-off).

```ini title="rulesmd.ini"
[MyBombWeapon] ; example WeaponType
Warhead=MyIvanBombWH
IvanBomb.DetonateOnSell=yes
```
