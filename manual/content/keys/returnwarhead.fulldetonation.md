---
key: ReturnWarhead.FullDetonation
summary: "Whether `ReturnWarhead` bursts as if it was fired."
see_also: [ReturnWarhead, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes"
---

`ReturnWarhead.FullDetonation` is a Phobos key. With `no` it only deals its area damage.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ReturnWarhead.FullDetonation=no
```
