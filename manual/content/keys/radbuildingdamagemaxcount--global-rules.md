---
key: RadBuildingDamageMaxCount
scope: global-rules
summary: "The most cells of a structure that one patch of radiation hurts it through at a time."
see_also: [RadApplicationDelay.Building, "system:radiation"]
when_omitted:
  kind: value
  value: "-1, no limit"
---

`RadBuildingDamageMaxCount` is a Phobos key. A number below 0 has no limit.

```ini title="rulesmd.ini"
[Radiation]
RadBuildingDamageMaxCount=2
```
