---
key: Grinding.AllowAllies
summary: "Whether this grinder takes the units of its owner's allies."
see_also: [Grinding, Grinding.AllowOwner]
when_omitted:
  kind: value
  value: "an ally's unit can be sent in, but the pointer does not offer it"
---

`Grinding.AllowAllies` is a Phobos key. With `yes`, the pointer of an ally's unit over the grinder offers to send it in. With `no`, the grinder refuses the unit. The credits go to the owner of the grinder.

```ini title="rulesmd.ini"
[YAGRND]
Grinding.AllowAllies=yes
```
