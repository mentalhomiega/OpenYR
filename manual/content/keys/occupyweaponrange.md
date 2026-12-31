---
key: OccupyWeaponRange
summary: "How far a garrisoned structure fires, in cells beyond half the shorter side of its foundation."
see_also: [OccupyDamageMultiplier, OccupyROFMultiplier, CanOccupyFire, Range, "system:garrisons"]
when_omitted:
  kind: value
  value: "5"
---

A [`CanOccupyFire=yes`](/keys/canoccupyfire/) structure with occupants fires this many cells far, plus half the shorter side of its foundation rounded down. The distance counts from the center of the structure. With the default of `5`, a structure of 1x1 cells reaches 5 cells, one of 2x2 or 3x3 cells reaches 6, and one of 4x4 cells reaches 7.

```ini title="rulesmd.ini"
[CombatDamage]
OccupyWeaponRange=6
```

This distance takes the place of the occupant weapon's [`Range`](/keys/range/#scope-weapontype) and of the structure's [`AirRangeBonus`](/keys/airrangebonus/). The weapon's [`MinimumRange`](/keys/minimumrange/) still applies, and a weapon with `Range=-2` still reaches everything. The structure looks for targets one cell farther than it fires.
