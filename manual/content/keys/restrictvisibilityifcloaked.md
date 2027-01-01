---
key: RestrictVisibilityIfCloaked
summary: "Whether enemies do not see the animation while its object is cloaked."
see_also: [DetachOnCloak, "system:animation-settings"]
when_omitted:
  kind: value
  value: "no"
---

`RestrictVisibilityIfCloaked` is a Phobos key. Enemies whose sensors reach the object still see it. The trail of an aircraft counts as an animation of that aircraft.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
RestrictVisibilityIfCloaked=yes
```
