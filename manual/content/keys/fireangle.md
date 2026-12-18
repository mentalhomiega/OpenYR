---
key: FireAngle
summary: The resting elevation of the object's barrel.
when_omitted:
  kind: context-dependent
  note: The barrel rests 11.25 degrees above level, unless the type's rules.ini section sets FireAngle. That value is counted in steps of about 1.4 degrees, not in degrees.
---

An object raises its barrel to this elevation when it is placed on the map, and keeps it there whether or not it has a target. The barrel does not tilt towards a target, however near or far it is.

A structure with `EMPulseCannon=yes` is the exception: it tilts its barrel to fire its pulse, and lowers it to level afterwards.

In art.ini the value is in degrees. Zero is level, a positive value raises the barrel, 90 points it straight up, and a negative value aims it below level. The engine keeps only whole degrees and converts them to its 256-step direction scale, rounding toward zero, so each step is about 1.4 degrees. `FireAngle=35`, for example, rests the barrel at 33.75 degrees.

```ini title="art.ini"
[MYARTY] ; the Image ID of a UnitType
FireAngle=35 ; the barrel rests about 34 degrees above level
```
