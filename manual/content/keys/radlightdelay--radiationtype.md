---
key: RadLightDelay
scope: radiationtype
summary: "The frames between two steps in which the glow fades."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadLightDelay` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadLightDelay=90
```
