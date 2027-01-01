---
key: PowerPlant.DamageFactor
summary: "How much of this power plant's output depends on its health, from 0 to 1."
see_also: [Power]
when_omitted:
  kind: value
  value: "1.0, all of it"
---

`PowerPlant.DamageFactor` is a Phobos key. A plant with half its health makes half its power at 1.0, three quarters of it at 0.5, and all of it at 0.

```ini title="rulesmd.ini"
[GAPOWR]
PowerPlant.DamageFactor=0.5
```
