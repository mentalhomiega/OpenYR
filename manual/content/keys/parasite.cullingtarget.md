---
key: Parasite.CullingTarget
summary: "The kinds of victim that the first bite kills."
see_also: [Culling, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "`infantry`"
---

`Parasite.CullingTarget` is a Phobos key. The list takes `infantry`, `units`, `aircraft`, `all` and `none`.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
Parasite.CullingTarget=infantry,units
```
