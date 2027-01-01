---
key: SmallFireDistances
summary: "The distance in cells of each small fire from the animation."
see_also: [SmallFireCount, "system:animation-settings"]
when_omitted:
  kind: value
  value: "0.25,0.625 with `Flamer=yes`, otherwise 0"
---

`SmallFireDistances` is a Phobos key. The last entry counts for the fires after it.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
SmallFireDistances=0.25,1.0
```
