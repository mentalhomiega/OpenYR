---
key: RadSiteWarhead.Detonate.Full
scope: global-rules
summary: "Whether the warhead set off at an object does all it can, or only its area damage."
see_also: [RadSiteWarhead.Detonate]
when_omitted:
  kind: value
  value: "yes"
---

`RadSiteWarhead.Detonate.Full` is a Phobos key. It needs `RadSiteWarhead.Detonate=yes`.

```ini title="rulesmd.ini"
[Radiation]
RadSiteWarhead.Detonate.Full=no
```
