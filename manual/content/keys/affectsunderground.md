---
key: AffectsUnderground
summary: "Whether the warhead hurts vehicles that are digging underground."
see_also: [AffectsGround, "system:warhead-effects"]
when_omitted:
  kind: value
  value: "no"
---

`AffectsUnderground` is a Phobos key. Its `CellSpread` must be above 0.

```ini title="rulesmd.ini"
[MyWarhead] ; example WarheadType
AffectsUnderground=yes
```
