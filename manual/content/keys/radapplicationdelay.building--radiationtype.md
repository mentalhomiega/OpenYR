---
key: RadApplicationDelay.Building
scope: radiationtype
summary: "The frames between two doses of radiation for a structure."
see_also: [RadBuildingDamageMaxCount, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadApplicationDelay.Building` is a Phobos key. With 0, structures take no damage from radiation.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadApplicationDelay.Building=16
```
