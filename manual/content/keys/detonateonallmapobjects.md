---
key: DetonateOnAllMapObjects
summary: "Whether the shot bursts on every object of the map that the other keys name, instead of at its target."
see_also: [DetonateOnAllMapObjects.AffectsTarget, DetonateOnAllMapObjects.AffectsHouse, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`DetonateOnAllMapObjects` is a Phobos key. `DetonateOnAllMapObjects.AffectsTarget` and `DetonateOnAllMapObjects.AffectsHouse` must name at least one kind each.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DetonateOnAllMapObjects=yes
```
