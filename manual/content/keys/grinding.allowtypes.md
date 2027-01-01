---
key: Grinding.AllowTypes
summary: "Lists the only units this grinder takes."
see_also: [Grinding.DisallowTypes]
when_omitted:
  kind: value
  value: "every type"
---

`Grinding.AllowTypes` is a Phobos key. A unit of another type cannot enter.

```ini title="rulesmd.ini"
[YAGRND]
Grinding.AllowTypes=E1,MTNK
```
