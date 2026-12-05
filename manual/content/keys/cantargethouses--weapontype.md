---
key: CanTargetHouses
scope: weapontype
summary: "Whose objects this weapon may fire at, as seen from the firer's owner."
see_also: [CanTarget]
when_omitted:
  kind: value
  value: "all"
---

`CanTargetHouses` is a Phobos key. It is a comma-separated list of these names, in any case:

| Name | Allows objects owned by |
|---|---|
| `owner` or `self` | The firer's owner. |
| `allies` or `ally` | Houses allied with the firer's owner. |
| `enemies` or `enemy` | Every other house. |
| `neutral` | A house whose country has `MultiplayPassive=yes`, whatever its alliances. |
| `team` | The owner and its allies. |
| `others` | Allies and enemies. |
| `all` | Everyone. |
| `none` | No one. |

A neutral house that `neutral` does not allow is judged as an ally or an enemy like any other house. The list applies only to objects: a ground target has no owner and passes. An unknown name is ignored and written to the debug log.

A refused target is treated as [`CanTarget`](/keys/cantarget/) treats one: the weapon does not fire at it, even on a force-fire order, an object does not pick it as a target, and an object with two weapons uses the other one against it.

```ini title="rulesmd.ini"
[MyRepairBeam] ; example WeaponType
CanTargetHouses=team ; fires only at the owner's and allies' objects
```
