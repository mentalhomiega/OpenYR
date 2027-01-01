---
key: RadLevelFactor
scope: radiationtype
summary: "The damage of each point of radiation."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadLevelFactor` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadLevelFactor=0.2
```
