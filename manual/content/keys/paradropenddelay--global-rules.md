---
key: ParadropEndDelay
scope: global-rules
summary: "The default of `ParadropEndDelay` for the types that do not set it."
see_also: ["system:aircraft-keys"]
when_omitted:
  kind: value
  value: "5"
---

`ParadropEndDelay` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
ParadropEndDelay=-1
```
