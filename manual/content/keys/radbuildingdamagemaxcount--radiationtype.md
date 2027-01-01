---
key: RadBuildingDamageMaxCount
scope: radiationtype
summary: "The most cells of a structure that one patch of radiation hurts it through at a time."
see_also: [RadApplicationDelay.Building, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadBuildingDamageMaxCount` is a Phobos key. A number below 0 has no limit.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadBuildingDamageMaxCount=2
```
