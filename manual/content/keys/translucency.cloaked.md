---
key: Translucency.Cloaked
summary: "The translucency of the animation while its object is cloaked: 0, 25, 50 or 75 percent."
see_also: [Translucency, DetachOnCloak, "system:animation-settings"]
when_omitted:
  kind: value
  value: "`Translucency`"
---

`Translucency.Cloaked` is a Phobos key. The animation needs `DetachOnCloak=no` to stay on the object. The value can change as the animation plays, with [keyframes](/systems/animation-settings/#keyframes).

```ini title="artmd.ini"
[MYANIM] ; example AnimType
Translucency.Cloaked=75
```
