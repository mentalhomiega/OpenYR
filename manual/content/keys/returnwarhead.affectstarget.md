---
key: ReturnWarhead.AffectsTarget
summary: "The kinds of firer that `ReturnWarhead` strikes."
see_also: [ReturnWarhead, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`ReturnWarhead.AffectsTarget` is a Phobos key. The list takes `land`, `water`, `empty`, `infantry`, `units`, `buildings`, `aircraft`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ReturnWarhead.AffectsTarget=infantry,units
```
