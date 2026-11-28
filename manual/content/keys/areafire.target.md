---
key: AreaFire.Target
summary: "Where an AreaFire weapon's shots land: the firer's cell, the firer itself, or a random cell in range."
see_also: [AreaFire, CanTarget, CanTargetHouses]
when_omitted:
  kind: value
  value: "base"
---

`AreaFire.Target` is a Phobos key for a weapon with [`AreaFire=yes`](/keys/areafire/#scope-weapontype). It takes one of these values:

| Value | Each shot lands on |
|---|---|
| `base` | The firer's own cell. |
| `self` | The firer itself, so the warhead's `Verses` against the firer's armor applies. |
| `random` | A cell drawn at random within the weapon's `Range`, rounded up to whole cells, the firer's own cell included. |

The weapon's [`CanTarget`](/keys/cantarget/) also applies to the place the shot lands. With `base` or `self`, the shot is not fired when the firer's cell, or an object in it, the firer included, is a kind `CanTarget` leaves out. With `random`, [`CanTargetHouses`](/keys/cantargethouses/) applies to the objects in the cell as well, and an empty cell passes only when `CanTarget` includes `empty`. The game draws as many cells as the range holds, some of them possibly more than once, and the shot lands on the first that passes; when none passes, the shot is not fired. A bridge counts as land for a firer on the bridge and for a cell whose bridge deck is level with the firer.

```ini title="rulesmd.ini"
[MyMortarBarrage] ; example WeaponType
AreaFire=yes
AreaFire.Target=random
Range=4
CanTarget=land,empty
```
