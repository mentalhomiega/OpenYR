---
key: DetachedReport
summary: "A sound that plays where the animation starts and stays there."
see_also: [Report, "system:animation-settings"]
when_omitted:
  kind: value
  value: "none"
---

`DetachedReport` is a Phobos key. It plays in addition to `Report`, which moves with the animation.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
DetachedReport=ExplosionSound
```
