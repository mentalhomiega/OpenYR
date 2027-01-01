---
key: Parasite.AllowWaterExit
scope: technotype
summary: "Whether a parasite can leave its victim on water."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "naval parasites only"
---

`Parasite.AllowWaterExit` is a Phobos key. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
Parasite.AllowWaterExit=no
```
