---
key: RadApplicationDelay
scope: radiationtype
summary: "The frames between two doses of radiation."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadApplicationDelay` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadApplicationDelay=16
```
