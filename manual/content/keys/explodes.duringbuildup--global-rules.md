---
key: Explodes.DuringBuildup
scope: global-rules
summary: "The default of `Explodes.DuringBuildup` for the types that do not set it."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "yes"
---

`Explodes.DuringBuildup` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
Explodes.DuringBuildup=no
```
