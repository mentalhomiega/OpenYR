---
key: ChangeOwner
summary: "Whether the targets join the firer's house."
see_also: [ChangeOwner.SetAsMindControl, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`ChangeOwner` is a Phobos key. Objects that are immune to mind control stay with their owner.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ChangeOwner=yes
```
