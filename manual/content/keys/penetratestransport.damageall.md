---
key: PenetratesTransport.DamageAll
summary: "Whether the damage goes to all passengers."
see_also: [PenetratesTransport.Level, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`PenetratesTransport.DamageAll` is a Phobos key. With `no` it goes to one of them, picked at random.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
PenetratesTransport.DamageAll=yes
```
