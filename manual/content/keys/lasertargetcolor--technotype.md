---
key: LaserTargetColor
scope: technotype
summary: The entry of `[ColorAdd]` that tints a structure this type marks for an airstrike.
see_also: ["AirstrikeLineColor", "Airstrike"]
when_omitted:
  kind: inherited
  note: The value in `[AudioVisual]`.
---

`LaserTargetColor` of a type is a Phobos key. It belongs to the type that calls the airstrike.

```ini title="rulesmd.ini"
[MYINFANTRY]
LaserTargetColor=5
```
