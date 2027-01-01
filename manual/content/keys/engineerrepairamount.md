---
key: EngineerRepairAmount
summary: "The health this structure gains from an engineer."
see_also: [Engineer]
when_omitted:
  kind: value
  value: "0, full health"
---

`EngineerRepairAmount` is a Phobos key. A positive number adds that many points. A negative number adds that many percent of full strength.

```ini title="rulesmd.ini"
[GAPOWR]
EngineerRepairAmount=-50
```
