---
key: RadApplicationDelay.Building
scope: global-rules
summary: "The frames between two doses of radiation for a structure."
see_also: [RadBuildingDamageMaxCount, "system:radiation"]
when_omitted:
  kind: value
  value: "0, structures take no damage"
---

`RadApplicationDelay.Building` is a Phobos key. With 0, structures take no damage from radiation.

```ini title="rulesmd.ini"
[Radiation]
RadApplicationDelay.Building=16
```
