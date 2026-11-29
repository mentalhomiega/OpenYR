---
key: SpawnsParticle.RangeMinimum
summary: "The least distance in cells from the animation's centre at which its spawned particles appear."
see_also: [SpawnsParticle, NumParticles]
when_omitted:
  kind: value
  value: "0.0"
---

`SpawnsParticle.RangeMinimum` is an Ares key for an animation with `SpawnsParticle`. Each of its `NumParticles` particles appears a random distance from the centre, between this value and [`SpawnsParticle.RangeMaximum`](/keys/spawnsparticle.rangemaximum/), in a random direction. A negative value lets the random distance be negative, which counts as its size. With both at 0 the particles appear on the centre, as without Ares; a maximum below the minimum counts as the minimum.

```ini title="rulesmd.ini"
[VIRUSANIM] ; an AnimType
SpawnsParticle.RangeMinimum=0.5
SpawnsParticle.RangeMaximum=1.5
```
