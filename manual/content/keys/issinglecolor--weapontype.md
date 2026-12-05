---
key: IsSingleColor
scope: weapontype
summary: "With yes, this weapon's laser is drawn as a thick beam of parallel lines in its own inner color."
see_also: [IsHouseColor, LaserInnerColor, LaserThickness]
when_omitted:
  kind: value
  value: "no"
---

`IsSingleColor` is a Phobos key. An [`IsLaser=yes`](/keys/islaser/) weapon with `IsSingleColor=yes` draws its beam as an [`IsHouseColor=yes`](/keys/ishousecolor/#the-thick-beam) beam does, with [`LaserInnerColor`](/keys/laserinnercolor/) in place of the house laser color. A weapon that also has `IsHouseColor=yes` draws a house colored beam and ignores this key.

The number of line pairs is the weapon's [`LaserThickness`](/keys/laserthickness/) when that is above `1`. Otherwise it is `2` for a vehicle, infantry or aircraft and what the `IsHouseColor` table gives for a structure. A beam of more than `3` pairs starts brighter, as a supported prism tower's beam does: its first pair is twice the inner color.

```ini title="rulesmd.ini"
[MyBlueBeam] ; example WeaponType
IsLaser=yes
IsSingleColor=yes
LaserInnerColor=74,81,189
LaserThickness=7
```
