---
key: AttachedAnimPosition
summary: "Where the animation sits on its object."
see_also: ["system:animation-settings"]
when_omitted:
  kind: value
  value: "`default`"
---

`AttachedAnimPosition` is a Phobos key. `default` keeps the place where it started, `center` is the middle of the object, and `ground` is the ground under it.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
AttachedAnimPosition=ground
```
