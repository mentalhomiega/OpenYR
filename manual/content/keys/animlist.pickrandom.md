---
key: AnimList.PickRandom
summary: "Whether the animation is picked from `AnimList` at random."
see_also: [AnimList, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`AnimList.PickRandom` is a Phobos key. Without this and `AnimList.CreateAll` the damage decides.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AnimList.PickRandom=yes
```
