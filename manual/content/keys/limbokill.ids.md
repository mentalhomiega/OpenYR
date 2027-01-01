---
key: LimboKill.IDs
summary: "Lists the numbers of the delivered structures that this superweapon removes."
see_also: [LimboDelivery.IDs, LimboKill.Counts]
when_omitted:
  kind: value
  value: "nothing is removed"
---

`LimboKill.IDs` is a Phobos key. The weapon removes structures that [`LimboDelivery.Types`](/keys/limbodelivery.types/) delivered under these numbers, from the houses that [`LimboKill.AffectsHouse`](/keys/limbokill.affectshouse/) names. Their owners lose them without an explosion.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
LimboKill.IDs=5
LimboKill.Counts=1
```
