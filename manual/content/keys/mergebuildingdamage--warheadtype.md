---
key: MergeBuildingDamage
scope: warheadtype
summary: "Whether a structure takes the damage to all its cells in reach as one hit."
see_also: [CellSpread, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "the value in `[CombatDamage]`"
---

`MergeBuildingDamage` is a Phobos key. Armor and multipliers then count once, and the hit is rounded once.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
MergeBuildingDamage=yes
```
