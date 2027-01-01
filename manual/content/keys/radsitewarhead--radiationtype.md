---
key: RadSiteWarhead
scope: radiationtype
summary: "The warhead of the damage."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadSiteWarhead` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadSiteWarhead=MyRadSite
```
