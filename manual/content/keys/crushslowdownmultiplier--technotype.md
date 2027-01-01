---
key: CrushSlowdownMultiplier
scope: technotype
summary: "The share of its speed that a `OmniCrusher=yes` vehicle keeps while it drives over something."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "1.0"
---

`CrushSlowdownMultiplier` is a Phobos key. `[General]` has the default. It works on vehicles with `Accelerates=yes`.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
CrushSlowdownMultiplier=0.3
```
