---
key: MindControlRangeLimit
summary: "The distance in cells beyond which this mind controller loses a unit it holds."
see_also: [MindControl, "system:mind-control"]
when_omitted:
  kind: value
  value: "-1, no limit"
---

`MindControlRangeLimit` is a Phobos key for an object with a [`MindControl=yes`](/keys/mindcontrol/) weapon. Above `0`, a unit it holds that is farther away than this many cells is freed at once and goes back to the house it was taken from, as when the controller lets it go. The distance is checked on every frame of the controller's own update. `0` or below sets no limit.

```ini title="rulesmd.ini"
[MyMindMaster] ; example InfantryType
MindControlRangeLimit=10
```
