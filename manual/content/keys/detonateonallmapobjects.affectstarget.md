---
key: DetonateOnAllMapObjects.AffectsTarget
summary: "The kinds of objects the shot bursts on."
see_also: [DetonateOnAllMapObjects, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`none`"
---

`DetonateOnAllMapObjects.AffectsTarget` is a Phobos key. The list takes `infantry`, `units`, `buildings`, `aircraft`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DetonateOnAllMapObjects.AffectsTarget=infantry,units
```
