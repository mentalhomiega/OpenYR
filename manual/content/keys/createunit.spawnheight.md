---
key: CreateUnit.SpawnHeight
summary: "The height above the ground the unit is created at."
when_omitted:
  kind: value
  value: "-1"
---

`CreateUnit.SpawnHeight` is a Phobos key. A value of 0 or more replaces the animation's own height, measured from the ground. -1 keeps the animation's height, but never below the ground. [`CreateUnit.AlwaysSpawnOnGround`](/keys/createunit.alwaysspawnonground/) overrides it.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.SpawnHeight=300
```
