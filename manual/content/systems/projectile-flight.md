---
title: Projectile flight and impact
summary: "Steps every projectile along one of two flight models each frame and settles where, and how many times, it detonates."
category: weapons-projectiles
keys:
  - ProjectileRange.ApplyModifiers
  - Vertical.AircraftFix
  - Arcing.AllowElevationInaccuracy
  - AA
  - Acceleration
  - Airburst
  - AirburstWeapon
  - AnimHigh
  - AnimLow
  - AnimPalette
  - AnimRate
  - Arcing
  - Arm
  - BallisticScatter
  - Bouncy
  - Cluster
  - CourseLockDuration
  - Degenerates
  - Dropping
  - Elasticity
  - Floater
  - Gravity
  - Height
  - High
  - HomingScatter
  - Image
  - Inaccurate
  - Inviso
  - MissileROTVar
  - MissileSpeedVar
  - Projectile
  - ProjectileRange
  - Proximity
  - Range
  - Ranged
  - RetargetAccuracy
  - ROT
  - Rotates
  - Scalable
  - Shadow
  - SpawnDelay
  - Speed
  - Splits
  - Splits.TargetingDistance
  - Splits.TargetCellRange
  - Airburst.RandomClusters
  - Airburst.TargetAsSource
  - AirburstWeapon.SourceScatterMin
  - AirburstWeapon.SourceScatterMax
  - Trailer
  - VeryHigh
  - Voxel
related:
  - type: key
    id: Splits.TargetingDistance.Cylindrical
    scope: bullettype
  - type: key
    id: Splits.AllowRepeatTargets
    scope: bullettype
  - type: key
    id: Splits.UseWeaponTargeting
    scope: bullettype
  - type: key
    id: Airburst.UseCluster
    scope: bullettype
  - type: key
    id: Airburst.TargetAsSource.SkipHeight
    scope: bullettype
  - type: key
    id: AirburstWeapon.ApplyFirepowerMult
    scope: bullettype
  - type: system
    id: firing-geometry
  - type: system
    id: emp-pulse
  - type: system
    id: laser-fences
  - type: system
    id: particle-systems
  - type: system
    id: target-selection
---

A projectile carries figures from the weapon that fired it. The weapon supplies the damage, the warhead, the launch speed, and the object credited with any kill. The projectile type decides how the shot travels, what ends its flight, and how many blasts it delivers.

[`ROT`](/keys/rot/#scope-bullettype) chooses between two flight models. A projectile with `ROT` above zero is steered: the missile autopilot turns it toward its target each frame and lifts it over the ground in the way. A projectile with `ROT=0` is ballistic: it follows the arc it was launched along and falls under gravity. Most settings on this page affect only one of the two models. A [`Vertical=yes`](/keys/vertical/) projectile follows neither: it flies straight along its launch direction, without gravity or steering.

[Firing geometry and beam weapons](/systems/firing-geometry/) covers where a shot appears and what is drawn alongside it. This page covers the shot itself, from the velocity it leaves with to the last blast it delivers.

## Projectile types in brief

A **BulletType** is a rules section describing one kind of shot. No list registers it. A weapon's [`Projectile=`](/keys/projectile/) names it, and a name the game has not seen before creates a new projectile type with default settings. A misspelled name therefore produces a projectile with none of the intended settings, and no error.

The weapon section holds how hard the shot hits, how far it can be fired, and how often. The projectile section holds how the shot flies, what it can be aimed at, and what its impact breaks into.

```ini title="rules.ini"
[MyRocketPod]      ; a WeaponType, registered by an object naming it as its Primary
Projectile=MYROCKET
Warhead=AP         ; a WarheadType registered in [Warheads]
Damage=60
Range=7

[MYROCKET]         ; a BulletType, registered by the weapon above naming it
Image=MISSILE      ; the art section its flight imagery is read from
ROT=5              ; above zero, so the missile autopilot flies it
Ranged=yes         ; checks its fuse every frame, as a steered projectile does
AA=yes
```

A projectile in flight occupies no cell. Nothing collides with it, and nothing that searches a cell for occupants finds it. It is always drawn with the airborne objects, whatever its height.

## What the shot leaves with

Five things are fixed at launch: the aim point, the direction, the pitch, the speed, and, on a steered or `Ranged=yes` projectile, the fuse.

The firer aims at its current target's position. When that target is a moving vehicle, the firer aims ahead of it, at where the vehicle will be when a shot at the speed of the firer's primary weapon arrives. On a projectile that is both [`Inaccurate=yes`](/keys/inaccurate/) and [`Arcing=yes`](/keys/arcing/), that aim point is then moved in a random direction by between half and all of [`BallisticScatter`](/keys/ballisticscatter/), or between the type's [`BallisticScatter.Min`](/keys/ballisticscatter.min/) and [`BallisticScatter.Max`](/keys/ballisticscatter.max/). A visible [`FlakScatter=yes`](/keys/flakscatter/) shell instead scatters in proportion to the distance to its target. The pitch and speed below are worked out for the moved point.

A steered projectile or a [`Dropping=yes`](/keys/dropping/) projectile leaves along the firer's gun heading, whichever way the target lies. Every other projectile leaves pointed at the aim point. The gun heading depends on the firer:

- a vehicle with a turret uses its turret facing;
- infantry and a vehicle without a turret use their body facing;
- an aircraft uses the heading its body is drawn at;
- a structure with a turret that is not a voxel uses its turret facing, rounded to one of 32 directions;
- any other structure, including one with a voxel turret, fires straight toward its target.

A lepton is the engine's distance unit. A cell is 256 leptons across and a terrain level is 104 leptons high, so 200 leptons is just under two terrain levels.

The pitch comes from the first of these rules that applies:

1. An [`Arcing=yes`](/keys/arcing/) projectile gets a ballistic arc to the aim point. The high arc is used when the weapon is [`Lobber=yes`](/keys/lobber/), or when the target stands higher above the firer than it is away horizontally. Otherwise the flat arc is used. An aim point higher than the firing point always gets a pitch of 45 degrees, whichever arc is used. The arc solver never refuses such a point, but the range check still reports a target that no arc reaches as out of range. At or below the firing point, the weapon does not fire when no arc at the launch speed reaches the aim point.
2. A [`Voxel=yes`](/keys/voxel/) projectile leaves level, or pointing straight down when it is also [`Vertical=yes`](/keys/vertical/).
3. Any other projectile leaves almost level, about 1.4 degrees up, unless the aim point is more than 200 leptons above or below the weapon's mounting. Then it is pitched at the aim point, with the height difference reduced by 20 leptons first.
   - When that happens and the firer's target is a structure, the aim height becomes 200 leptons for each point of the structure's [`Height`](/keys/height/#scope-buildingtype). That height is counted from the map's zero height, not from the ground the structure stands on.

A ballistic projectile does not use the weapon's [`Speed=`](/keys/speed/#scope-weapontype). It leaves at a speed worked out from gravity and the horizontal distance from the weapon's mounting to the target at the moment it is fired: the speed that carries a 45-degree shot 1.2 times that distance. That speed is then capped at half the distance to the aim point. An arcing shot's arc is worked out at the capped speed. The firer's range test still uses a speed worked out from the weapon's [`Range=`](/keys/range/).

A steered or `Vertical=yes` projectile leaves at 1 lepton a frame, whatever the distance, and works up to the weapon's `Speed=` in flight, as [steered flight](#steered-flight) describes. A firer with [`RadialFireSegments`](/keys/radialfiresegments/) sends its shots out in a fan instead of along the heading above, and its vertical projectiles leave at full speed.

A steered projectile and a [`Ranged=yes`](/keys/ranged/) projectile use a fuse. The fuse is set on the target's position at the moment of launch, not on the predicted aim point. It stays shut for the projectile's [`Arm`](/keys/arm/) delay, except that a shot at an aircraft is armed at once. The `Arm` page covers when the fuse trips.

An [`Inviso=yes`](/keys/inviso/) projectile skips the flight. It is placed directly on its target's position as it is launched. If a raised [firestorm wall](/systems/laser-fences/#projectiles) lies on the path, the wall consumes it instead.

:::caution[An aircraft replaces the launch velocity]
When an aircraft fires, it rewrites the projectile's velocity after launch. The rewrite depends on the projectile's exact `ROT`.

| `ROT` | Velocity after launch |
| --- | --- |
| `0` | Level, along the aircraft's heading, at the aircraft's current speed. The arc, pitch and speed worked out above are discarded, so an [`Arcing=yes`](/keys/arcing/) bomb dropped from the air does not follow its weapon's arc |
| `1` | Pointed straight at the target's center in three dimensions, at the full [`Speed=`](/keys/speed/#scope-weapontype) of the aircraft's primary weapon, whichever weapon fired. It does not start along the gun heading at 1 lepton a frame |
| `2` or more | Unchanged |
:::

## The turn

Every object takes its turn each frame in the order it was placed on the map, and a projectile is placed when it is fired. A projectile therefore normally moves after its target in the same frame, and sees the target where this frame left it. An object that leaves the map and returns, such as a unit leaving a transport, moves to the back of the order.

Each turn runs these steps in order:

1. A [`Dropping=yes`](/keys/dropping/) projectile is marked to detonate.
2. When [`AnimLow`](/keys/animlow/) or [`AnimHigh`](/keys/animhigh/) is not zero, the flight animation counts down toward its next frame.
3. On every frame of the game clock that is a multiple of the trail delay, a [`Trailer`](/keys/trailer/) puff is left at the position the projectile is about to leave. The delay is [`SpawnDelay`](/keys/spawndelay/#scope-bullettype), 3 unless the art sets it, or the longer delay a [`Scalable=yes`](/keys/scalable/) type has been given.
4. One of the two flight models moves the projectile, and may mark it to detonate.
5. The projectile takes up its new position. If it now stands in a raised [firestorm wall](/systems/laser-fences/#projectiles) that does not let it through, the wall consumes it and the turn ends.
6. A projectile not already marked goes through the standing tests: cliffs, walls and solid buildings for a type subject to them, depth below the ground, and the anti-aircraft proximity test. [What ends a flight](#what-ends-a-flight) lists them.
7. A steered or `Ranged=yes` projectile checks its fuse.
8. A projectile that is not marked, and whose fuse has not tripped, keeps flying. A [`Degenerates=yes`](/keys/degenerates/) projectile then loses 1 point of damage, down to a floor of 5. Any other projectile detonates and is removed.

A shot takes its first turn later in the frame it is fired, once every object ahead of it in the turn order has moved. A barrel does not change this: a shot from a weapon with a barrel takes that one turn, like any other shot.

## Steered flight

The autopilot flies a projectile whose `ROT` is above zero. It homes on the target itself, at the point weapons aim at on it, and reads that point again every frame.

Each frame the autopilot moves the projectile's speed toward the weapon's figure, gaining [`Acceleration`](/keys/acceleration/#scope-bullettype) leptons a frame. A projectile already faster than that figure slows by half of `Acceleration` a frame, rounded down.

A new steered projectile is launching until it reaches that speed, unless the weapon's [`Speed=`](/keys/speed/#scope-weapontype) is `16` or more. `Speed=` is written on a 0-to-100 scale, and `16` converts to 40 leptons a frame. While launching, the projectile gains 1 lepton every other frame instead of `Acceleration`. It keeps its heading, and its pitch turns toward the target by less than one degree a frame. A projectile type with [`CourseLockDuration=`](/keys/courselockduration/) above `0` instead launches for that many frames whatever its speed, and gains `Acceleration` each frame while it does.

After launching, the projectile may turn by up to its turn allowance each frame. The allowance is measured in 256ths of a full turn. It swings between `ROT` and `ROT` × (1 + 2 × [`MissileROTVar`](/keys/missilerotvar/)) over a 15-frame cycle, rounded down, which makes missiles weave. The cycle is offset for each projectile, so missiles fired together do not all weave in step. Within one cell of the target the allowance is multiplied by 1.5.

The heading turns toward the target by up to the full allowance. The pitch follows one of two branches. The projectile follows the terrain only when all of these hold:

- the target is not an aircraft;
- **Any of:** the projectile is [`Airburst=yes`](/keys/airburst/); the horizontal distance to the target is over three cells, or over six for a [`VeryHigh=yes`](/keys/veryhigh/) projectile;
- the turn allowance this frame is more than 1.

Otherwise the projectile dives.

A launching projectile's turn allowance is zero, so it never follows terrain. It always takes the dive branch, which is what turns its pitch slightly. At a `MissileROTVar` of `0.5` or less, a `ROT=1` projectile's allowance never exceeds 1, so it always dives. A `ROT` of 2 or more always passes the allowance test.

Terrain following looks six frames of travel ahead and holds the projectile above the ground there. The clearance is one terrain level for each whole cell still to the target, up to five levels. An `Airburst=yes` or `VeryHigh=yes` projectile holds ten levels instead. When the projectile is more than 20 leptons off that height, it is moved 18 leptons toward it each frame. Its pitch turns at half the allowance: toward a 45-degree climb when it is more than half a level too low, toward an 11-degree descent when it is more than half a level too high, and toward level flight otherwise.

In a dive, the pitch turns straight toward the target at just over half the allowance.

[`VeryHigh`](/keys/veryhigh/) raises the clearance and starts the dive farther out. [`Airburst`](/keys/airburst/) raises the clearance and keeps following the terrain all the way to the target, as long as the other two conditions hold.

The projectile has arrived when the distance still to go is no more than half its speed per frame, or when it is at ground level. That distance counts only a quarter of the height difference, or none of it for an `Airburst=yes` projectile. A projectile that arrives in the air is moved onto its homing point, unless it is `Airburst=yes`.

A steered projectile that stops gaining on its target detonates instead of circling it forever. After its first 60 frames past launching, the engine keeps a running average of how fast the projectile closes on its target. The flight ends when that average is at least 0 but below 1 lepton a frame. A projectile that is losing ground has a negative average, so this test does not stop it. `Airburst=yes` and `VeryHigh=yes` projectiles are exempt, because both are meant to stay above their targets.

A steered projectile that crosses the height of a bridge deck over a bridge cell, from above or below, ends its flight at deck height.

:::note[What a shot does when its target is gone]
A projectile loses its target when that target is destroyed, captured, enters a transport or a structure, or starts to cloak. If the target was on the ground, the projectile flies on to the cell it stood on and goes off there, so it can still hurt what is beside it. If the target was in the air, a steered projectile has nothing to home on. It turns toward a 45-degree climb at its turn allowance and keeps flying at its speed. It goes off once it is at least [`MissileSafetyAltitude`](/keys/missilesafetyaltitude/) leptons above the ground, or when it reaches the ground. A projectile slower than 1 lepton a frame counts as arrived and goes off where it is.
:::

## Ballistic flight

Each frame, a ballistic projectile's vertical speed drops by [`[AudioVisual] Gravity`](/keys/gravity/), or by half of it for a [`Floater=yes`](/keys/floater/) projectile. The projectile then moves by its whole velocity.

Several tests below ignore friendly objects: those that belong to the firer's house or to a house allied with it.

A projectile forgets its firer when the firer is destroyed, captured, enters a transport or a structure, or starts to cloak. For the rest of its flight nothing counts as friendly, so the shot can go off on its own side's units and structures.

The projectile has landed when a step takes it below ground level, through a bridge deck, or into an obstacle. What follows depends on whether it still knows its firer:

- A projectile that has forgotten its firer is placed on the ground or deck it struck and detonates.
- A projectile that still knows its firer detonates on a bridge deck it crossed, at deck height. Ground and obstacles do not stop it: it flies on below the surface along its arc. It goes off when it reaches the target's cell, four terrain levels below the ground, at a cliff or wall that stops a [`SubjectToCliffs=yes`](/keys/subjecttocliffs/) or [`SubjectToWalls=yes`](/keys/subjecttowalls/) projectile, or by one of the other checks below. A blast below the ground goes off on the ground above it.

[`Bouncy`](/keys/bouncy/) and [`Elasticity`](/keys/elasticity/#scope-bullettype) are read but change nothing.

An obstacle is a structure or a wall in the cell, and it counts only while the projectile is less than 150 leptons above the ground. These structures do not stop the shot:

- the structure that fired it;
- a [slack laser fence segment](/systems/laser-fences/#what-a-live-run-stops);
- a one-cell structure whose type names an [`UndeploysInto`](/keys/undeploysinto/) vehicle;
- a friendly structure.

Walls have no exemptions, so a wall stops a shot that has forgotten its firer whoever owns the wall. Only three overlays count as walls in this test: the ones at positions 2, 26 and 243 of the `[OverlayTypes]` list, counting from 0. The stock list puts `GAWALL`, `NAWALL` and `GAFWLL` there.

Three projectile settings stop a shot of either flight model, whether or not its firer is remembered:

- [`SubjectToCliffs=yes`](/keys/subjecttocliffs/) stops it at a cliff;
- [`SubjectToWalls=yes`](/keys/subjecttowalls/) stops it at any wall short of its target's cell;
- [`SubjectToBuildings=yes`](/keys/subjecttobuildings/) stops it at a building that is solid at its height.

The [`High=`](/keys/high/) keys have no effect on a shot.

Four more checks can end a ballistic flight after the move, in this order. A check that ends the flight skips the ones after it.

1. A projectile that enters the cell its target's center was in at launch, or a cell of the structure standing there, goes off when it was less than two terrain levels (208 leptons) above the ground at the start of the turn, and is moved onto the target when it is close enough, as [Where the blast lands](#where-the-blast-lands) describes. A shell that comes down short of a target on a slope flies on below the ground into this cell.
2. A projectile goes off when an object that is not friendly stands in the cell the projectile just entered, within 128 leptons (half a cell) of it. It goes off on that object, unless it is [`Inaccurate=yes`](/keys/inaccurate/).
3. A projectile that has left the playfield is removed at its previous position without detonating, even if it had just landed.
4. A projectile moving slower than 10 leptons a frame, and lying within 10 leptons of the ground, detonates where it lies.

### Shots at cliffs

These results were measured in Yuri's Revenge with a Rhino, a Grizzly and an IFV, and the engine gives the same ones:

| Shot | Result |
| --- | --- |
| Cannon at a target on the edge of a four-level cliff top, two cells away on the low ground | Hits |
| Cannon at a target on the edge of a four-level cliff top, three cells away on the low ground | Misses. The shell reaches the target's cell four levels below the ground there, so it goes off on the cliff edge and is not moved onto the target |
| Cannon at a target behind a four-level cliff face, with cliff cells on the line between them | Does not fire. The tank drives to a point on the high ground and fires from there, because the shell is [`SubjectToCliffs=yes`](/keys/subjecttocliffs/) |
| IFV missile from a cliff top at a target four levels below, three cells away | Misses. The missile goes off on the cliff edge |
| IFV missile down, or cannon up, a two-level slope, three cells away | Hits |

## What ends a flight

This table gathers every way a flight ends, in the order a turn tests them. The middle column gives the flight model each applies to. The last column says where the blast is placed, since several of these move the projectile first.

| What ends the flight | Applies to | Where it goes off |
| --- | --- | --- |
| The projectile is [`Dropping=yes`](/keys/dropping/) | Both | Where it stands, one frame's travel from where it was launched |
| It has arrived: half a frame's travel or less to go, or it is at ground level | Steered | On its homing point, unless it is [`Airburst=yes`](/keys/airburst/) or at ground level |
| It has stopped gaining on its target | Steered | Where it stands. `Airburst=yes` and [`VeryHigh=yes`](/keys/veryhigh/) are exempt |
| It crossed the height of a bridge deck | Steered | At deck height |
| It landed after its firer was forgotten, or crossed a bridge deck | Ballistic | On the ground or deck it struck |
| It entered its target's cell less than 208 leptons above the ground | Ballistic | Where it stands, then moved onto the target as described below |
| It came within 128 leptons of an object that is not friendly, in the cell it just entered | Ballistic | On that object, unless it is [`Inaccurate=yes`](/keys/inaccurate/) |
| It left the playfield | Ballistic | Nowhere. It is removed without a blast |
| It is moving slower than 10 leptons a frame and lies within 10 leptons of the ground | Ballistic | Where it lies |
| It stands in a raised [firestorm wall](/systems/laser-fences/#projectiles) that does not let it through | Both | Nowhere. The wall consumes it without a blast |
| A cliff, wall or solid building stops a type that is [`SubjectToCliffs`](/keys/subjecttocliffs/), [`SubjectToWalls`](/keys/subjecttowalls/) or [`SubjectToBuildings`](/keys/subjecttobuildings/) | Both | Where it stands |
| It is four terrain levels (416 leptons) or more below ground level, or it is a [`FlakScatter=yes`](/keys/flakscatter/) projectile below both the ground and its target's center | Both | On the ground above it |
| It is [`AA=yes`](/keys/aa/) and within 128 leptons of the aircraft or other airborne object it is chasing | Both | Where it stands |
| It has flown its weapon's [`ProjectileRange`](/keys/projectilerange/) | `Ranged=yes` | Where it stands |
| Its fuse tripped | Steered or `Ranged=yes`, but never a `Dropping=yes` projectile | Where it stands. A trip within 64 leptons of the fuse point moves it onto the target, as described below |

## Where the blast lands

A `Vertical=yes` projectile also ends its flight when it meets the ground, crosses a bridge deck or climbs above [`DetonationAltitude`](/keys/detonationaltitude/).

The blast does not always go off where the projectile stood. Up to three moves pull it onto the target, applied in this order. None of them applies once the projectile has lost a target in the air. A projectile whose target on the ground is gone uses that target's cell instead.

1. The blast moves onto the target's center when the projectile is neither [`Airburst=yes`](/keys/airburst/) nor [`Inaccurate=yes`](/keys/inaccurate/), and **Any of:**
   - the fuse tripped within 64 leptons of the point it was set on;
   - a ballistic shot went off on entering its target's cell. It must also have come down within 384 leptons (a cell and a half) of the target, or within six times its speed if that is farther. Only half the height difference counts toward that distance.
2. The blast moves onto the target's center when it is within 32 leptons of it. `Airburst=yes` and [`Inaccurate=yes`](/keys/inaccurate/) projectiles skip this move.
3. Unless the warhead is [`EMEffect=yes`](/keys/emeffect/), or the projectile is [`Airburst=yes`](/keys/airburst/), [`Splits=yes`](/keys/splits/) or [`Inaccurate=yes`](/keys/inaccurate/), the blast moves onto a nearby target. An airborne target within 128 leptons of the projectile pulls the blast onto the point weapons aim at on it. Any other target within 42 leptons pulls the blast onto its position, and a structure's distance is measured to its edge.

Between the second move and the third, a projectile that is not steered, not [`Arcing=yes`](/keys/arcing/), and not [`Airburst=yes`](/keys/airburst/) or [`Inaccurate=yes`](/keys/inaccurate/) blasts at its fuse point, the target's position at launch. A test that forces the blast where the projectile stands, such as the cliff, wall, below-ground or anti-aircraft test, keeps it there. [`Splits=yes`](/keys/splits/) projectiles and [`EMEffect=yes`](/keys/emeffect/) warheads do not use the fuse point.

The warhead decides what the blast does. [`AnimList`](/keys/animlist/) chooses the explosion by damage, [`SplashList`](/keys/splashlist/) replaces it over water, and [`CellSpread`](/keys/cellspread/) and [`PercentAtMax`](/keys/percentatmax/) set how far the damage reaches and how it thins with distance. An [`EMEffect=yes`](/keys/emeffect/) warhead spends the damage as [a pulse](/systems/emp-pulse/) instead.

## Clusters and splitting

[`Cluster`](/keys/cluster/) counts one of two things, and [`Splits`](/keys/splits/) chooses which. An `Airburst=yes` projectile does not split unless it sets `Splits=yes`.

An ordinary projectile repeats its whole detonation `Cluster` times. The first blast lands on the point of impact. Each later blast lands one to two cells from that same point, in a random direction, so the blasts do not walk away from it. [`ClusterScatter.Min`](/keys/clusterscatter.min/) and [`ClusterScatter.Max`](/keys/clusterscatter.max/) change that distance.

A splitting projectile detonates once and then releases `Cluster` bomblets of its [`AirburstWeapon`](/keys/airburstweapon/). The split runs in this order, which decides what a bomblet can still target:

1. The carrier's blast, explosion and lighting flash happen.
2. The candidate list is built from the objects within five cells, or [`Splits.TargetingDistance`](/keys/splits.targetingdistance/), of the carrier's target, or of the carrier itself when its target is a cell or with [`AroundTarget=no`](/keys/aroundtarget/). Objects the carrier's blast destroyed are already gone. When the list holds fewer than `Cluster` objects, random cells within three of the same point fill it up.
3. Each bomblet keeps the carrier's target at the [`RetargetAccuracy`](/keys/retargetaccuracy/) chance, and otherwise draws from the list.
4. The bomblets are created at the carrier's position, pointing straight down. That position ignores the 32-lepton move onto the target.

An `Airburst=yes` projectile that does not split detonates once and then fires its `AirburstWeapon` once at each of the nine cells around the burst, with the weapon's `Damage` as written. [`AirburstSpread`](/keys/airburstspread/) changes which cells it fires at.

### Phobos cluster keys

These Phobos keys change the bomblets of a splitting or `Airburst=yes` projectile. A projectile that sets none of them, with none of their `[CombatDamage]` defaults set, behaves as described above.

| Key | What it changes |
| --- | --- |
| [`Splits.TargetingDistance`](/keys/splits.targetingdistance/) | The five-cell candidate distance |
| [`Splits.TargetingDistance.Cylindrical`](/keys/splits.targetingdistance.cylindrical/#scope-bullettype) | Leaves height out of that distance |
| [`Splits.TargetCellRange`](/keys/splits.targetcellrange/) | The three-cell reach of the random cell targets; below 0, no cells |
| [`Splits.AllowRepeatTargets`](/keys/splits.allowrepeattargets/#scope-bullettype) | Bomblets cycle through the candidates instead of using each once |
| [`Splits.UseWeaponTargeting`](/keys/splits.useweapontargeting/#scope-bullettype) | Only objects the `AirburstWeapon` could target are candidates |
| [`Airburst.UseCluster`](/keys/airburst.usecluster/#scope-bullettype) | An Airburst fires at only `Cluster` of its cells, picked evenly or with [`Airburst.RandomClusters`](/keys/airburst.randomclusters/) at random |
| [`Airburst.TargetAsSource`](/keys/airburst.targetassource/) | Bomblets start at their targets, at the projectile's height with [`Airburst.TargetAsSource.SkipHeight`](/keys/airburst.targetassource.skipheight/#scope-bullettype) |
| [`AirburstWeapon.SourceScatterMin`](/keys/airburstweapon.sourcescattermin/) and [`AirburstWeapon.SourceScatterMax`](/keys/airburstweapon.sourcescattermax/) | Bomblets start a random distance away |
| [`AirburstWeapon.ApplyFirepowerMult`](/keys/airburstweapon.applyfirepowermult/#scope-bullettype) | Bomblets carry the firer's firepower |

A candidate is still any object placed on the map that has finished entering it and has strength left; Phobos also leaves out sinking objects. Phobos also tests the carrier's own projectile `AA` and the warhead's house keys when `Splits.UseWeaponTargeting` is off; this engine does not. The Phobos keys `AirburstWeapon.UseFiringEffects`, `AirburstWeapon.HeadToTarget` and `AirburstWeapon.RadialFireSegments` are not read, so bomblets show no firing animation or sound and start pointing down.

## Where a projectile's artwork is read from

Write `Image=` in a projectile's rules section, even when it would name the section itself. Repeat it in every rules file that declares the section, including a map's rules. A section without `Image=` clears the projectile's image name.

Every object type reads [`Image=`](/keys/image/) with its current image name as the default, and that name starts as the section name. A projectile then reads `Image=` a second time, with an empty default. When the section does not set `Image=`, the second read leaves the projectile with no image name.

The art settings read after that point are affected:

- The shape artwork survives, because it was already loaded under the earlier name and a failed load keeps it.
- [`Trailer`](/keys/trailer/), [`SpawnDelay`](/keys/spawndelay/#scope-bullettype) and [`Rotates`](/keys/rotates/) are not read at all.
- [`AnimLow`](/keys/animlow/), [`AnimHigh`](/keys/animhigh/), [`AnimRate`](/keys/animrate/) and [`AnimPalette`](/keys/animpalette/) are looked up in an art section with an empty name, so they are not found.

These seven settings keep their defaults, or the values an earlier file gave them. An art section named after the projectile does not supply them either. Each of their key pages records the effect on that setting.

:::danger[Give every voxel projectile an `Image=` in every rules file]
The voxel model is loaded after the image name has been cleared, so the load fails, and a failed voxel load discards any model the projectile already had. The projectile stays [`Voxel=yes`](/keys/voxel/) with no model behind it. The game crashes the first time it draws such a projectile, which happens once the projectile is on screen, not under fog, and not [`Inviso=yes`](/keys/inviso/).
:::

## Phobos keys

An arcing shot at higher or lower ground misses by a little, as in Yuri's Revenge. `Arcing.AllowElevationInaccuracy=no` on the projectile, or in `[CombatDamage]` for all, corrects the throw.

A `Vertical` projectile of an aircraft takes the speed of the aircraft. With `Vertical.AircraftFix=yes` it drops straight down. `ProjectileRange.ApplyModifiers=yes` makes range bonuses of the firer count for `ProjectileRange`. Both are on for rules written for Phobos.
