---
key: CreateUnit.AlwaysSpawnOnGround
summary: "The unit is created on the ground even when the animation is in the air."
when_omitted:
  kind: value
  value: "no"
---

`CreateUnit.AlwaysSpawnOnGround` is a Phobos key. With `yes` the unit stands at ground level, or bridge level on a bridge, and [`CreateUnit.SpawnHeight`](/keys/createunit.spawnheight/) and [`CreateUnit.SpawnParachutedInAir`](/keys/createunit.spawnparachutedinair/) do nothing. Without it, an animation in the air leaves its unit in the air: a vehicle falls, a jumpjet is sent to the ground and an aircraft idles.

```ini title="artmd.ini"
[MyAnim] ; example AnimationType
CreateUnit.AlwaysSpawnOnGround=yes
```
