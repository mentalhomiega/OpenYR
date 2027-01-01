---
key: Detonate.Weapon
summary: "The weapon whose shot goes off at the target cell when this superweapon fires."
see_also: [Detonate.Warhead, Detonate.AtFirer]
when_omitted:
  kind: value
  value: "no weapon goes off"
---

`Detonate.Weapon` is a Phobos key. The shot bursts at once, with the damage and the warhead of the weapon. [`Detonate.Damage`](/keys/detonate.damage/) replaces its damage.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Detonate.Weapon=MyNukeWeapon
```
