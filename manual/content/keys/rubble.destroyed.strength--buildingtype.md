---
key: Rubble.Destroyed.Strength
scope: buildingtype
summary: "The strength the structure Rubble.Destroyed puts in this structure's place starts with."
see_also: ["Rubble.Destroyed", "Rubble.Destroyed.Owner"]
when_omitted:
  kind: value
  value: "0, full strength"
---

The value is measured against the full `Strength` of the new structure's type:

- From 1 up to that full strength, the new structure starts with exactly that much.
- From -1 to -99, it starts with that percentage of its full strength, rounded down and at least 1 point: `-50` is half.
- Any other value, such as 0 or a number above full strength, gives full strength.

An Ares key.

```ini title="rulesmd.ini"
[MYBUNKER] ; example BuildingType
Rubble.Destroyed=MYBUNKERRUINS
Rubble.Destroyed.Strength=-25
```
