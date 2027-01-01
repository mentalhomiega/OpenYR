---
key: StartFacing
scope: buildingtype
summary: "The direction of this structure's turret when it is placed, from 0 to 255."
see_also: [StartFacing.Random, BuildingStartFacing]
when_omitted:
  kind: value
  value: "the value of `BuildingStartFacing` in `[General]`, then `StartFacing` in its art section"
---

`StartFacing` is a Phobos key. 0 is north, 64 is east, 128 is south and 192 is west. A structure that stands on the map from the start keeps the direction the map gives it.

```ini title="rulesmd.ini"
[GAPILL]
StartFacing=128
```
