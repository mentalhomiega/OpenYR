---
key: Damage.ApplyOncePerLoop
summary: "Whether the animation deals its `Damage` once in each loop."
see_also: [Damage.Delay, "system:animation-settings"]
when_omitted:
  kind: value
  value: "no"
---

`Damage.ApplyOncePerLoop` is a Phobos key. It does so on frame `Damage.Delay` minus 1, and on frame 1 without a `Damage.Delay`.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
Damage.ApplyOncePerLoop=yes
```
