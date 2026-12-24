---
key: SW.AITargeting.Constraints
scope: superweapontype
summary: "Names conditions that must hold before the computer fires this superweapon."
see_also: ["system:superweapons"]
when_omitted:
  kind: value
  value: "none"
---

A list of `enemy` (the house has an enemy), `offensive_cell_set` and `offensive_cell_clear` (the preferred target cell is set or clear), `defensive_cell_set` and `defensive_cell_clear` (the defensive cell is), `lightningstorm_inactive`, `dominator_inactive`, `attacked` (a structure of the house was attacked within the last minute) and `lowpower`. All listed conditions must hold.

The list counts for a superweapon of any `Type`, with or without [`SW.AITargeting`](/keys/sw.aitargeting/).

A player's own click under [`SW.UseAITargeting=yes`](/keys/sw.useaitargeting/) is not held back by `attacked`, `lowpower`, `lightningstorm_inactive` and `dominator_inactive`. [`SW.AutoFire=yes`](/keys/sw.autofire/) follows them all.

```ini title="rulesmd.ini"
[MySpecial] ; example SuperWeaponType
SW.AITargeting.Constraints=enemy,lowpower
```

See [Ai targeting modes](/systems/superweapons/#ai-targeting-modes).
