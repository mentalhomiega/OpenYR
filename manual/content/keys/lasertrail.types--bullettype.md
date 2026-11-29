---
key: LaserTrail.Types
scope: bullettype
summary: "The laser trail types a projectile draws, from its art section."
see_also: ["system:laser-trails"]
when_omitted:
  kind: value
  value: "none"
---

`LaserTrail.Types` is a Phobos key, written in the projectile's art section in `artmd.ini`. It lists laser trail types from `[LaserTrailTypes]`, and the projectile draws one trail of each from where it was fired to where it bursts. A name `[LaserTrailTypes]` does not list is left out. See [Laser trails](/systems/laser-trails/).

```ini title="artmd.ini"
[LaserTrailTypes]
0=RedStreak

[RedStreak] ; example LaserTrailType
Color=255,64,0
Thickness=2

[MyMissile] ; example projectile art
LaserTrail.Types=RedStreak
```
