---
key: Parasite.AllowWaterExit
scope: global-rules
summary: "The default of `Parasite.AllowWaterExit` for the types that do not set it."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "naval parasites only"
---

`Parasite.AllowWaterExit` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
Parasite.AllowWaterExit=no
```
