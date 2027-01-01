---
key: RadHasInvoker
scope: global-rules
summary: "Whether the damage of the radiation counts for the object that left it, while that object is alive."
see_also: [RadHasOwner, "system:radiation"]
when_omitted:
  kind: value
  value: "no"
---

`RadHasInvoker` is a Phobos key. Kills then give it experience.

```ini title="rulesmd.ini"
[Radiation]
RadHasInvoker=yes
```
