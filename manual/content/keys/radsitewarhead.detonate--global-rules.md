---
key: RadSiteWarhead.Detonate
scope: global-rules
summary: "Whether the warhead goes off at each object in the radiation in place of plain damage."
see_also: [RadSiteWarhead, RadSiteWarhead.Detonate.Full]
when_omitted:
  kind: value
  value: "no"
---

`RadSiteWarhead.Detonate` is a Phobos key. Its animations and its `CellSpread` then work as in a blast.

```ini title="rulesmd.ini"
[Radiation]
RadSiteWarhead.Detonate=yes
```
