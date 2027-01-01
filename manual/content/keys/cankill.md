---
key: CanKill
summary: "Whether the warhead can destroy its target."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`CanKill` is a Phobos key. With `no` the target keeps at least 1 point of strength.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
CanKill=no
```
