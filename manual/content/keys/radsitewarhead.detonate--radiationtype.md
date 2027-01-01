---
key: RadSiteWarhead.Detonate
scope: radiationtype
summary: "Whether the warhead goes off at each object in the radiation in place of plain damage."
see_also: [RadSiteWarhead, RadSiteWarhead.Detonate.Full]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadSiteWarhead.Detonate` is a Phobos key. Its animations and its `CellSpread` then work as in a blast.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadSiteWarhead.Detonate=yes
```
