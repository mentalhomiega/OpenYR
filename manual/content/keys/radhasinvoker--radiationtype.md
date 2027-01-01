---
key: RadHasInvoker
scope: radiationtype
summary: "Whether the damage of the radiation counts for the object that left it, while that object is alive."
see_also: [RadHasOwner, "system:radiation"]
when_omitted:
  kind: value
  value: "the value in `[Radiation]`"
---

`RadHasInvoker` is a Phobos key. Kills then give it experience.

```ini title="rulesmd.ini"
[MyRadiation] ; example RadiationType
RadHasInvoker=yes
```
