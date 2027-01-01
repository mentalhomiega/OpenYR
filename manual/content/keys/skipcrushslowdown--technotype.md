---
key: SkipCrushSlowdown
scope: technotype
summary: "Whether a vehicle does not slow down while it crushes something."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "no"
---

`SkipCrushSlowdown` is a Phobos key. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
SkipCrushSlowdown=yes
```
