---
key: BuildTime.Speed
summary: The minutes this type takes per 1000 credits of build cost, in place of BuildSpeed.
see_also: [BuildSpeed, BuildTime.Cost, "system:production"]
when_omitted:
  kind: inherited
  note: "[General] BuildSpeed."
---

`BuildTime.Speed` replaces [`BuildSpeed`](/keys/buildspeed/) in this type's base build time: the base time in game frames is the build cost times `BuildTime.Speed` times 0.9 frames per credit. A value below `0` is the same as leaving the key out. A value of `0` gives a base time of 0, which [production steps](/systems/production/#production-steps) raise to the shortest build.

A `Wall=yes` BuildingType that sets `BuildTime.Speed` is not multiplied by [`WallBuildSpeedCoefficient`](/keys/wallbuildspeedcoefficient/). The other adjustments in [How long it takes](/systems/production/#how-long-it-takes) still apply.

```ini title="rulesmd.ini"
[FV] ; example VehicleType
BuildTime.Speed=2 ; 600 credits take 1080 frames before the other adjustments
```
