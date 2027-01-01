---
key: RadLevelMax
scope: radiationtype
summary: "The most radiation of this kind a cell counts when it does damage."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadLevelMax` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadLevelMax=500
```
