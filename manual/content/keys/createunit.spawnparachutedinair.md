---
key: CreateUnit.SpawnParachutedInAir
summary: "An airborne animation creates its unit under a parachute."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit.SpawnParachutedInAir` is a Phobos key. It applies when the animation is at least two levels above the ground and [`CreateUnit.AlwaysSpawnOnGround`](/keys/createunit.alwaysspawnonground/) is off. An aircraft is never parachuted.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.SpawnParachutedInAir=yes
```
