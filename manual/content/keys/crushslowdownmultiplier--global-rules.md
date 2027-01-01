---
key: CrushSlowdownMultiplier
scope: global-rules
summary: "The default of `CrushSlowdownMultiplier` for the types that do not set it."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "1.0"
---

`CrushSlowdownMultiplier` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
CrushSlowdownMultiplier=0.3
```
