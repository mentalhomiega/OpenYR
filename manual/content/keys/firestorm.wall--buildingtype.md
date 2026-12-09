---
key: Firestorm.Wall
scope: buildingtype
summary: "Another name for FirestormWall, except in the sale of a structure."
see_also: [FirestormWall]
when_omitted:
  kind: value
  value: "the value of FirestormWall"
---

`Firestorm.Wall=yes` makes the structure a firestorm wall section, as [`FirestormWall=yes`](/keys/firestormwall/) does, and `Firestorm.Wall=no` turns the flag off. The structure type reads `FirestormWall` first and `Firestorm.Wall` second, so the second wins when both are present.

One use of the flag does not follow the Ares name. A structure with no build-up animation is not sold, except a firestorm wall, which a sale removes (the computer's fire sale included). That check reads `FirestormWall` only, as the game's own code does, so a structure with only `Firestorm.Wall=yes` (the dummy buildings of some Mental Omega co-operative maps) survives a sale.

```ini title="rulesmd.ini"
[MYWALL] ; example BuildingType
Firestorm.Wall=yes
```
