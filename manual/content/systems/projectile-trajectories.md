---
title: Projectile trajectories
summary: "Phobos flight paths for projectiles: straight lines, falls from a turning point above the target, and thrown arcs that can bounce."
category: weapons-projectiles
keys:
  - Trajectory
  - Arcing
  - Vertical
  - Inviso
  - Trajectory.Speed
  - Gravity
  - SubjectToGround
  - Height
  - Speed
related:
  - type: system
    id: projectile-flight
---

A projectile with the Phobos key `Trajectory` flies along a path of its own. It takes the place of `Arcing`, `ROT`, `Vertical` and `Inviso`, which are then ignored. The keys follow the Phobos documentation's [Projectile trajectories](https://phobos.readthedocs.io/en/latest/New-or-Enhanced-Logics.html#projectile-trajectories) section.

```ini title="rulesmd.ini"
[MyLance] ; example Projectile
Trajectory=Straight
Trajectory.Speed=80
Trajectory.Straight.PassThrough=yes
Trajectory.Straight.DetonationDistance=8
Trajectory.Straight.ProximityImpact=-1
Trajectory.Straight.ProximityWarhead=MyLanceHitWH
Trajectory.Straight.ProximityDamage=60
```

`Trajectory.Speed` is the speed in leptons a frame, 100 by default. Distances are in cells, and heights are in leptons. `Gravity` gives a projectile its own fall, with or without a trajectory; without it the `Gravity` of `[General]` applies.

## Straight

The projectile flies in a straight line. Every key starts with `Trajectory.Straight.`

| Key | Default | Effect |
|---|---|---|
| `DetonationDistance` | `0.4` | The projectile bursts this close to its target. With `PassThrough=yes` it is the distance flown from the firer, and a negative number keeps that distance as the full range for a nearer target. 0 turns it off. |
| `ApplyRangeModifiers` | `no` | The firer's range modifiers also change `DetonationDistance`. |
| `TargetSnapDistance` | `0.5` | A projectile that bursts this close to its target bursts on it. |
| `PassThrough` | `no` | The projectile flies on through its target. |
| `PassDetonate`, `PassDetonateWarhead`, `PassDetonateDamage` | `no`, none, `0` | A warhead goes off along the way. Without a warhead the weapon's own is used. |
| `PassDetonateDelay`, `PassDetonateInitialDelay` | `1`, `0` | The frames between two such blasts, and before the first. |
| `PassDetonateLocal` | `no` | These blasts happen on the ground below. |
| `ProximityImpact` | `0` | How many objects beside the way the projectile can hit before it bursts. A negative number has no limit. |
| `ProximityWarhead`, `ProximityDamage`, `ProximityRadius` | none, `0`, `0.7` | What such a hit does, and how near an object must be. |
| `ProximityDirect`, `ProximityMedial` | `no`, `no` | The hit damages the object only, or goes off at the projectile. |
| `ProximityAllies`, `ProximityFlight` | `no`, `no` | Allies, and objects in the air, count too. |
| `ThroughVehicles`, `ThroughBuilding` | `yes`, `yes` | With `no`, such an object in the way stops the projectile. |
| `SubjectToGround` | `no` | The projectile bursts where it meets the ground. |
| `ConfineAtHeight` | `0` | The height above the ground the projectile tries to keep. |
| `EdgeAttenuation`, `CountAttenuation` | `1.0`, `1.0` | The share of the damage left at the end of the weapon's range, and after each hit. |

## Bombard

The projectile climbs to a turning point and comes down on its target from there. Every key starts with `Trajectory.Bombard.`

| Key | Default | Effect |
|---|---|---|
| `Height` | `0` | The height of the turning point. |
| `FallPercent`, `FallPercentShift` | `100%`, `0%` | Where the turning point is on the way to the target, and how far it can shift at random. |
| `FallScatter.Min`, `FallScatter.Max`, `FallScatter.Linear` | `0`, `0`, `no` | How far the turning point can be off at random, in a ring or only to the sides. |
| `FreeFallOnTarget` | `yes` | The projectile appears above the target and falls. With `no` it flies there from the turning point, at `FallSpeed`. |
| `NoLaunch` | `no` | The projectile starts at the turning point. |
| `FallSpeed` | `0` | The speed after the turn; 0 keeps `Trajectory.Speed`. |
| `DetonationDistance`, `TargetSnapDistance` | `0.4`, `0.5` | As for a straight line. |
| `DetonationHeight`, `EarlyDetonation` | `-1`, `no` | The projectile bursts when it sinks below this height above where it started, or with `yes` when it climbs above it. |
| `TurningPointAnims` | none | One of these animations plays at the turning point. |
| `SubjectToGround` | `no` | As for a straight line. |

## Parabola

The projectile is thrown, falls under its gravity and can bounce. Every key starts with `Trajectory.Parabola.`

| Key | Default | Effect |
|---|---|---|
| `OpenFireMode` | `Speed` | What is fixed for the throw: `Speed`, `Height`, `Angle`, `SpeedAndHeight`, `HeightAndAngle` or `SpeedAndAngle`. The rest follows from the distance. |
| `ThrowHeight`, `LaunchAngle` | `600`, `30` | The height of the throw in leptons, and its angle in degrees. |
| `DetonationDistance`, `TargetSnapDistance` | `0.5`, `0.5` | As for a straight line. |
| `DetonationAngle`, `DetonationHeight` | `-90`, `-1` | The projectile bursts when it points lower than this angle, or sinks below this height above where it started. |
| `BounceTimes`, `BounceOnWater` | `0`, `no` | How often it bounces, and whether it also does on water. |
| `BounceDetonate`, `BounceAttenuation`, `BounceCoefficient` | `no`, `0.8`, `0.8` | Whether the warhead goes off at each bounce, and the share of the damage and the speed it keeps. |

## Keys of all three

These come after the prefix of any of the three.

| Key | Default | Effect |
|---|---|---|
| `LeadTimeCalculate` | `no` | The shot aims ahead of a moving target. |
| `OffsetCoord` | `0,0,0` | Moves the aiming point forward, to the side and up. |
| `MirrorCoord` | `yes` | Every second shot of a burst goes to the other side. |
| `RotateCoord`, `AxisOfRotation` | `0`, `0,0,1` | The shots of a burst fan out over this angle, around this axis. |
| `UseDisperseBurst` | `no` | With `yes` the burst number does not turn the shot. The Phobos key counts for a trajectory that is not in a released version. |
