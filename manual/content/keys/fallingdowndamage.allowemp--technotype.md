---
key: FallingDownDamage.AllowEMP
scope: technotype
summary: "Whether an object that fell because of an EMP takes `FallingDownDamage`."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "yes"
---

`FallingDownDamage.AllowEMP` is a Phobos key. `[CombatDamage]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
FallingDownDamage.AllowEMP=no
```
