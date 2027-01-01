---
key: LimboDelivery.Types
summary: "Lists the structures this superweapon gives the firing house without placing them on the map."
see_also: [LimboDelivery.IDs, LimboKill.IDs]
when_omitted:
  kind: value
  value: "nothing is delivered"
---

`LimboDelivery.Types` is a Phobos key. A delivered structure cannot be seen, attacked or sold, but it serves its owner as if it stood on the map: it makes or drains power, counts as a prerequisite and grants its superweapons. A type whose `BuildLimit` the house has reached is not delivered. Without [`LimboDelivery.RollChances`](/keys/limbodelivery.rollchances/) or weights, every listed structure is delivered.

`LimboDelivery.RandomWeights0`, `LimboDelivery.RandomWeights1` and so on give each listed structure a weight for a roll, and each roll then delivers one structure. `LimboDelivery.RandomWeights` is the same as `LimboDelivery.RandomWeights0`. A roll without weights of its own uses those of roll 0.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
LimboDelivery.Types=GAPOWR
LimboDelivery.IDs=5
```
