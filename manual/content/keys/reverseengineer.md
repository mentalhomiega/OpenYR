---
key: ReverseEngineer
summary: "Whether the firer's house learns to build the types of the targets."
see_also: ["system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`ReverseEngineer` is a Phobos key. Types with `CanBeReversed=no` are not learned.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
ReverseEngineer=yes
```
