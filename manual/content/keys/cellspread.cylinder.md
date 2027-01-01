---
key: CellSpread.Cylinder
summary: "Whether the reach of the warhead ignores height."
see_also: [CellSpread, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`CellSpread.Cylinder` is a Phobos key. Every object above or below the blast is then as near as the place under it.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
CellSpread.Cylinder=yes
```
