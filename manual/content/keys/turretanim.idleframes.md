---
key: TurretAnim.IdleFrames
summary: "The frames this structure's turret animation has for each of its 32 facings while idle."
see_also: [TurretAnim, TurretAnim.IdleRate]
when_omitted:
  kind: value
  value: "1"
---

`TurretAnim.IdleFrames` is a Phobos key. The artwork of `TurretAnim` holds the idle frames of all 32 facings first, then those of [`TurretAnim.LowPowerIdleFrames`](/keys/turretanim.lowpoweridleframes/), [`TurretAnim.FiringFrames`](/keys/turretanim.firingframes/) and [`TurretAnim.LowPowerFiringFrames`](/keys/turretanim.lowpowerfiringframes/). The frames of one facing follow each other.

```ini title="rulesmd.ini"
[ATESLA]
TurretAnim.IdleFrames=4
TurretAnim.IdleRate=3
TurretAnim.FiringFrames=6
```
