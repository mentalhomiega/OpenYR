---
key: FallingDownDamage.AllowEMP
scope: global-rules
summary: "The default of `FallingDownDamage.AllowEMP` for the types that do not set it."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "yes"
---

`FallingDownDamage.AllowEMP` is a Phobos key. The section of a type can have its own value.

```ini title="rulesmd.ini"
[CombatDamage]
FallingDownDamage.AllowEMP=no
```
