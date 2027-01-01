---
key: Layer.UseObjectLayer
summary: "The layer of an animation on an object."
see_also: [Layer, "system:animation-settings"]
when_omitted:
  kind: value
  value: "the ground layer"
---

`Layer.UseObjectLayer` is a Phobos key. `yes` is the layer of the object, and `no` is the animation's own `Layer`.

```ini title="artmd.ini"
[MYANIM] ; example AnimType
Layer.UseObjectLayer=yes
```
