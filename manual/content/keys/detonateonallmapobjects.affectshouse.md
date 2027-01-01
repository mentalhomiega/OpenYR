---
key: DetonateOnAllMapObjects.AffectsHouse
summary: "The owners of the objects the shot bursts on."
see_also: [DetonateOnAllMapObjects, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`none`"
---

`DetonateOnAllMapObjects.AffectsHouse` is a Phobos key. The list takes `owner`, `allies`, `enemies`, `neutral`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DetonateOnAllMapObjects.AffectsHouse=enemies
```
