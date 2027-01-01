---
key: DebrisTypes.Limit
summary: "Whether the types of `DebrisTypes` are thrown once each at most, with `DebrisMaximums` pieces."
see_also: [DebrisMinimums, DebrisMaximums, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "yes with more than one entry in `DebrisTypes`"
---

`DebrisTypes.Limit` is a Phobos key. It counts for warheads and for objects that are destroyed. With `no` the list starts over until `MaxDebris` is reached. A warhead or object with this key or `DebrisMinimums` can reach `MaxDebris` itself.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
DebrisTypes.Limit=no
```
