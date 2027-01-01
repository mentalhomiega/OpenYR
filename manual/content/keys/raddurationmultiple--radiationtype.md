---
key: RadDurationMultiple
scope: radiationtype
summary: "The frames a patch lasts for each point of its level."
see_also: [RadType, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadDurationMultiple` is a Phobos key. A kind on the `[RadiationTypes]` list can set its own value in its section.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadDurationMultiple=1
```
