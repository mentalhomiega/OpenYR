---
key: UnlimboDetonate.ForceLocation
summary: "Whether the firer is put down exactly where the shot bursts."
see_also: [UnlimboDetonate, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`UnlimboDetonate.ForceLocation` is a Phobos key. With `no` it takes the nearest free cell it can stand on.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
UnlimboDetonate.ForceLocation=yes
```
