---
key: TiberiumExplosiveWarhead
summary: "The warhead of the blast a destroyed harvester's ore sets off, under Ares rules."
see_also: [TiberiumExplosive, TiberiumExplosiveAnim, CellSpread]
when_omitted:
  kind: value
  value: "none, so the blast does no damage"
---

`TiberiumExplosiveWarhead` in `[CombatDamage]` is an Ares key, used with `TiberiumExplosive=yes`. When a harvester carrying ore or gems is destroyed, its load blows up with a strength equal to the sum, over each tiberium type it carries, of the amount carried times that type's [`Power`](/keys/power/#scope-tiberium). Under Ares rules (rules that declare `[ArmorTypes]`) the blast uses this warhead, and only its own [`CellSpread`](/keys/cellspread/) sets how far it reaches. Without this key, or with a blast of 0, it does no damage, and with the map's harvester truce on there is no blast. Without Ares rules the blast keeps the Tiberian Sun form: a 1.5-cell blast through `C4Warhead`.

```ini title="rulesmd.ini"
[CombatDamage]
TiberiumExplosive=yes
TiberiumExplosiveWarhead=HarvBlastWH
```
