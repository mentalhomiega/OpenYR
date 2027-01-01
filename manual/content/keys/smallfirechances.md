---
key: SmallFireChances
summary: "The chance of each small fire."
see_also: [SmallFireCount, "system:animation-settings"]
when_omitted:
  kind: value
  value: "0.5,1.0 with `Flamer=yes`, otherwise 1.0"
---

`SmallFireChances` is a Phobos key. The last entry counts for the fires after it.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
SmallFireChances=1.0,0.5
```
