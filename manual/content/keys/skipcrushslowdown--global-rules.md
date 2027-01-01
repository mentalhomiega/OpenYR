---
key: SkipCrushSlowdown
scope: global-rules
summary: "The default of `SkipCrushSlowdown` for the types that do not set it."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "no"
---

`SkipCrushSlowdown` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
SkipCrushSlowdown=yes
```
