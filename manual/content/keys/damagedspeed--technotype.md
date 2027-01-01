---
key: DamagedSpeed
scope: technotype
summary: "The share of its speed a vehicle keeps below `ConditionYellow`."
see_also: ["system:unit-motion"]
when_omitted:
  kind: value
  value: "0.75"
---

`DamagedSpeed` is a Phobos key. `[General]` has the default.

```ini title="rulesmd.ini"
[MYUNIT] ; example object type
DamagedSpeed=0.4
```
