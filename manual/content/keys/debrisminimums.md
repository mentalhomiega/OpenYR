---
key: DebrisMinimums
summary: "The least number of pieces of each type of `DebrisTypes`."
see_also: [DebrisMaximums, DebrisTypes.Limit, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "0 for each type"
---

`DebrisMinimums` is a Phobos key. It also counts for objects that are destroyed.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DebrisMinimums=1,2
```
