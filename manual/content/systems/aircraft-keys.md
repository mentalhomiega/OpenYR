---
title: Paradrops and aircraft keys
summary: "Phobos keys for planes that drop troops, and for what aircraft do over and after an attack."
category: units-movement
keys:
  - ParadropDelay
  - ParadropEndDelay
  - ParadropMission
  - AIParadropMission
  - SpawnFromEdge
  - RetreatToEdge
  - SpawnDistanceFromTarget
  - SpawnHeight
  - FiringForceScatter
  - IsALoaner
  - ExtendedAircraftMissions.FastScramble
  - LandingDir
  - VoicePickup
  - Powered.KillSpawns
  - AircraftFiringForceScatter
  - AircraftSpawnFromEdge
  - AircraftRetreatToEdge
related:
  - type: system
    id: drop-pods
---

These keys go in the section of an aircraft, unless the table names another one. They follow the Phobos documentation. Where a key of the same name exists in `[General]`, it holds the default for all types.

## Paradrops

| Key | Default | Effect |
|---|---|---|
| `ParadropDelay` | `5` | The frames between two paratroopers. `[General]` has the default. |
| `ParadropEndDelay` | `5` | The frames the plane flies on after the last one. `[General]` has the default. Below zero, the plane flies straight on until it is off the map. |
| `ParadropMission` | none | The mission an infantry or vehicle type takes up where it lands, for a human player. `[General]` has the default. |
| `AIParadropMission` | none | The same for a computer player. |
| `SpawnFromEdge` | `default` | The map edge a plane for a paradrop or an airstrike comes from: `owner` for the edge of its owner, `closest` for the one closest to the target, or `random`. `[General]` has `AircraftSpawnFromEdge`. |
| `RetreatToEdge` | `default` | The edge it leaves over, with the same values. `[General]` has `AircraftRetreatToEdge`. |
| `SpawnDistanceFromTarget` | none | How far from the target the plane appears, in cells. |
| `SpawnHeight` | none | How high above the ground it appears, in leptons. |

Without a mission key, soldiers and vehicles keep the order the game gives them. Phobos sends the vehicles of a computer player hunting even without the key.

## Attacks and airfields

| Key | Default | Effect |
|---|---|---|
| `FiringForceScatter` | `yes` | The objects around the target scatter when the aircraft fires. `[General]` has `AircraftFiringForceScatter`. |
| `IsALoaner` | as the game decides | Whether the aircraft counts as one that only visits the map. |
| `ExtendedAircraftMissions.FastScramble` | `ExtendedAircraftMissions` | The aircraft takes off at once when its airfield is destroyed, instead of dying with it. |
| `LandingDir` | `PoseDir` | The facing at which it lands, from 0 to 255. With a number below zero, an aircraft that needs no airfield keeps the facing it has. |
| `VoicePickup` | `VoiceMove` | The reply of a Carryall that is sent to pick up a vehicle. |
| `Powered.KillSpawns` | `no` | In a structure's section: without power it gives up its target, and its spawned aircraft in the air are lost. |
