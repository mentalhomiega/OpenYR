---
key: MissileSafetyAltitude
summary: "How high a homing projectile whose airborne target is gone must be before it detonates."
see_also: ["system:projectile-flight", MissileROTVar]
when_omitted:
  kind: value
  value: "500"
---

```ini title="rulesmd.ini"
[General]
MissileSafetyAltitude=750
```

A [homing](/keys/rot/#scope-bullettype) projectile that has lost a target in the air detonates once it is at least this many leptons above the ground. A projectile slower than 1 lepton a frame [goes off at once](/systems/projectile-flight/#steered-flight) where it is instead, so this value does not apply to it. One whose target on the ground is gone flies on to the cell the target stood on.
