---
key: ReturnWarhead.AffectsHouse
summary: "The houses whose firers `ReturnWarhead` strikes, as seen from the target."
see_also: [ReturnWarhead, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`all`"
---

`ReturnWarhead.AffectsHouse` is a Phobos key. The list takes `owner`, `allies`, `enemies`, `neutral`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ReturnWarhead.AffectsHouse=enemies
```
