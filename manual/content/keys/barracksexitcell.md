---
key: BarracksExitCell
summary: "The cell at which soldiers leave this barracks, counted from its own cell."
see_also: [ExitCoord]
when_omitted:
  kind: value
  value: "the exit of its kind of barracks"
---

`BarracksExitCell` is a Phobos key. The value is an X and a Y offset. If a soldier cannot enter the cell, the nearest free cell beside the structure is used.

```ini title="rulesmd.ini"
[GAPILE]
BarracksExitCell=1,2
```
