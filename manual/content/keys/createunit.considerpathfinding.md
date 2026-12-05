---
key: CreateUnit.ConsiderPathfinding
summary: "The unit is placed on a clear cell near the animation when its own cell is blocked."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit.ConsiderPathfinding` is a Phobos key. When the animation's cell is blocked for the unit's speed type, the nearest clear cell is used. Without it the unit is placed where the animation is, if the game allows.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.ConsiderPathfinding=yes
```
