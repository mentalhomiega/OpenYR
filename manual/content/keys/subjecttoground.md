---
key: SubjectToGround
summary: "Makes a weapon with this projectile treat a target as blocked when the line to it passes below the ground."
see_also: [SubjectToCliffs, SubjectToWalls, SubjectToElevation, TurretOffset]
when_omitted:
  kind: value
  value: "no"
---

`SubjectToGround` is a Phobos key. With `yes`, a vehicle or soldier does not fire a weapon with this projectile at a target when the straight line from its muzzle to the target dips below the ground. It counts the target as out of reach, as for a wall or cliff in the way. The test applies after the wall and cliff tests and does not change where the projectile flies.

The muzzle is predicted, not read from the firer's current pose. It is the weapon's firing offset applied from the centre of the cell the firer stands on, turned to face the target, and with a turret the [`TurretOffset`](/keys/turretoffset/) is added. A weapon with several shots per volley is measured from its centre line. The line is sampled once per cell step from the muzzle to the target's own cell.

The test never blocks a structure, an aircraft, a passenger inside a transport, or a shot at a target in the air.

```ini title="rulesmd.ini"
[MyArtilleryShell] ; example Projectile
SubjectToGround=yes
```
