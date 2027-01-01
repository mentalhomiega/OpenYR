---
key: DestroyAnim.Random
scope: global-rules
summary: "The default of `DestroyAnim.Random` for the types that do not set it."
see_also: ["system:unit-service-keys"]
when_omitted:
  kind: value
  value: "yes"
---

`DestroyAnim.Random` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[General]
DestroyAnim.Random=no
```
