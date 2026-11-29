---
key: SpawnsParticle.RangeMaximum
summary: "The greatest distance in cells from the animation's centre at which its spawned particles appear."
see_also: [SpawnsParticle, NumParticles]
when_omitted:
  kind: value
  value: "0.0"
---

`SpawnsParticle.RangeMaximum` is an Ares key for an animation with `SpawnsParticle`: the upper end of the random distance from the centre at which each spawned particle appears, with [`SpawnsParticle.RangeMinimum`](/keys/spawnsparticle.rangeminimum/) the lower end. It must be at least the minimum; a smaller value counts as the minimum.

```ini title="rulesmd.ini"
[VIRUSANIM] ; an AnimType
SpawnsParticle.RangeMaximum=2
```
