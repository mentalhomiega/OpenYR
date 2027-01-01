---
title: Launch and return of spawned aircraft
summary: "Phobos keys for what a carrier launches, when its aircraft attack, how far they follow a target, and where they return to it."
category: weapons-projectiles
keys:
  - Spawns
  - Spawns.Queue
  - InitialSpawnsNumber
  - SpawnsNumber
  - Spawner.DelayFrames
  - Spawner.AttackImmediately
  - Spawner.UseTurretFacing
  - Spawner.LimitRange
  - Spawner
  - Spawner.ExtraLimitRange
  - Spawner.RecycleRange
  - Spawner.RecycleCoord
  - Spawner.RecycleOnTurret
  - Spawner.RecycleAnim
related:
  - type: system
    id: spawned-aircraft
  - type: system
    id: aircraft-operations
---

These keys go in the section of the type that launches aircraft with [`Spawns`](/keys/spawns/). They follow the Phobos documentation.

## What a carrier launches

| Key | Default | Effect |
|---|---|---|
| `Spawns.Queue` | none | The aircraft types of the carrier's places, in order. Places beyond the end of the list hold the type in `Spawns`. |
| `InitialSpawnsNumber` | `SpawnsNumber` | How many aircraft a new carrier holds. The others are made as if they had been lost. |
| `Spawner.DelayFrames` | 10 for missiles, 20 for aircraft | The frames between two launches. |

## Attack

| Key | Default | Effect |
|---|---|---|
| `Spawner.AttackImmediately` | `no` | An aircraft attacks as soon as it is in the air, and does not wait for the others. Also in `[General]`, for the types that do not set it. |
| `Spawner.UseTurretFacing` | `no` | An aircraft leaves in the direction of the carrier's turret. Also in `[General]`. |
| `Spawner.LimitRange` | `no` | The aircraft come back when their target is farther from the carrier than its longest weapon with `Spawner=yes` reaches. |
| `Spawner.ExtraLimitRange` | `0` | Cells added to that range. |

## Return

| Key | Default | Effect |
|---|---|---|
| `Spawner.RecycleRange` | `-1` | An aircraft is taken in within this many cells of its place on the carrier. With a negative value it has to be over that place. Also in `[General]`. |
| `Spawner.RecycleCoord` | `0,0,0` | The place the aircraft return to, as forward, sideways and height offsets from the carrier. |
| `Spawner.RecycleOnTurret` | `no` | The offset turns with the turret and not with the body. Also in `[General]`. |
| `Spawner.RecycleAnim` | none | An animation where an aircraft is taken in. With several, one is picked at random. |

```ini title="rulesmd.ini"
[CARRIER]
Spawns.Queue=HORNET,HORNET,ORCA
InitialSpawnsNumber=1
Spawner.AttackImmediately=yes
Spawner.LimitRange=yes
Spawner.ExtraLimitRange=5
```
