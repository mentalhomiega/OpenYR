---
key: CanTarget
scope: weapontype
summary: "The kinds of target this weapon may fire at."
see_also: [CanTargetHouses, "Primary", "Secondary"]
when_omitted:
  kind: value
  value: "all"
---

`CanTarget` is a Phobos key. It is a comma-separated list of these names, in any case:

| Name | Allows |
|---|---|
| `land` | A target standing on a cell that is not water. A bridge over water counts as land. |
| `water` | A target standing on a water cell. |
| `empty` | A cell with no object on it, such as a ground target of a force-fire order. |
| `infantry` | Soldiers. |
| `units` | Vehicles and aircraft, and a one-cell structure that undeploys into a vehicle. |
| `buildings` | Other structures. |
| `aircraft` | Nothing on its own for this key: aircraft already count as `units`. |
| `all` | Everything. |
| `none` | Nothing. |

A target must pass two tests. Its cell must be allowed: a list that names `land` or `water` limits the cells to that kind, a list that names neither allows any cell, and an empty cell also needs `empty`. An object in the air is not judged by its cell. An object must also be of a kind the list names, so a list of only `land`, `water` or `empty` never fires at an object. An unknown name is ignored and written to the debug log.

A weapon that refuses a target cannot fire at it, even on a force-fire order. An object does not pick a target its chosen weapon refuses. When an object has two weapons, the second is not used against a target it refuses and the first is not used against a target it refuses; the usual weapon choice applies when both allow the target. An object with several weapons on separate turrets or a gattling weapon is not switched this way. As a projectile's `ShrapnelWeapon`, the weapon throws no shrapnel at an object it refuses.

```ini title="rulesmd.ini"
[MyAntiTankGun] ; example WeaponType
CanTarget=units,infantry ; never fires at structures or at the ground
```
