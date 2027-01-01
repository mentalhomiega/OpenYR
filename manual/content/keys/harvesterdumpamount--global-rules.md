---
key: HarvesterDumpAmount
scope: global-rules
summary: "The default of `HarvesterDumpAmount` for the types that do not set it."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "0"
---

`HarvesterDumpAmount` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
HarvesterDumpAmount=3
```
