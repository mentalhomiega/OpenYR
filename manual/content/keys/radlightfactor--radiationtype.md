---
key: RadLightFactor
scope: radiationtype
summary: "The brightness of the glow for each point of radiation."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadLightFactor` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadLightFactor=0.1
```
