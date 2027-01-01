---
key: Detonate.Warhead
summary: "The warhead that goes off at the target cell when this superweapon fires."
see_also: [Detonate.Weapon, Detonate.Warhead.Full]
when_omitted:
  kind: value
  value: "no warhead goes off"
---

`Detonate.Warhead` is a Phobos key. Its damage is [`Detonate.Damage`](/keys/detonate.damage/). [`Detonate.Weapon`](/keys/detonate.weapon/) comes before this key when a weapon sets both.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
Detonate.Warhead=MyWarhead
Detonate.Damage=200
```
