---
title: Sight, teams and the end of units
summary: "Phobos keys for who sees an object, what it does for its owner, and what is left of it."
category: units-movement
keys:
  - RevealHouses
  - RadarInvisibleToHouse
  - PsychicDetectable
  - Power
  - TeamMember.ConsideredAs
  - Harvester.CanGuardArea
  - Harvester.CanGuardArea.RequireTarget
  - HarvesterDumpAmount
  - CrateGoodie.RerollChance
  - VoiceEnterGrinder
  - Explodes.DuringBuildup
  - DestroyAnim.Random
  - Slaved.OwnerWhenMasterKilled
  - UnitPowerDrain
  - TypeSelectUseIFVMode
  - ExitThroughRoof
  - ForbidParallelAIQueues
  - ForbidParallelAIQueues.Infantry
  - ForbidParallelAIQueues.Vehicle
  - ForbidParallelAIQueues.Navy
  - ForbidParallelAIQueues.Aircraft
  - ForbidParallelAIQueues.Building
related:
  - type: system
    id: unit-motion
---

These keys go in the section of an object, unless the table names another one. They follow the Phobos documentation.

## Who sees it

| Key | Default | Effect |
|---|---|---|
| `RevealHouses` | the owner, and its allies with `AllyReveal` | The houses that see what the object sees, such as `owner`, `team`, `all` or `none`. The section of a country and `[AudioVisual]` can have a default. |
| `RadarInvisibleToHouse` | `enemies` | The houses whose radar leaves out an object with `RadarInvisible=yes`. |
| `PsychicDetectable` | `yes` | Whether a structure with `PsychicDetectionRadius` shows the orders of the unit. |

## Work for the owner

| Key | Default | Effect |
|---|---|---|
| `Power` | `0` | The power a unit makes, or uses with a negative number, when `[General]` has `UnitPowerDrain=yes`. |
| `TeamMember.ConsideredAs` | none | The types in whose place a team can take this unit from the map. A computer player does not build it for them. |
| `Harvester.CanGuardArea` | `no` | The harvester of a human player can guard an area. |
| `Harvester.CanGuardArea.RequireTarget` | `no` | It then goes back to the ore when nothing to attack is in reach. |
| `HarvesterDumpAmount` | `0` | How much ore a harvester unloads at a time. Zero is all of one kind. `[General]` has the default. |
| `CrateGoodie.RerollChance` | `0` | The chance that a crate picks another vehicle after it has picked this one. |
| `VoiceEnterGrinder` | `VoiceEnter` | The reply of a unit that is sent into a grinder. |

`[General]` also has `TypeSelectUseIFVMode`. With `yes`, selecting all units of a type takes only the `Gunner=yes` vehicles that have the same weapon as the selected one.

## Factories of computer players

With `AllowParallelAIQueues=no`, a computer player works one factory of each kind at a time. These keys in `[GlobalControls]` do so for single kinds: `ForbidParallelAIQueues.Infantry`, `ForbidParallelAIQueues.Vehicle`, `ForbidParallelAIQueues.Navy`, `ForbidParallelAIQueues.Aircraft` and `ForbidParallelAIQueues.Building`. In the section of a type, `ForbidParallelAIQueues=yes` does so for that type.

With `ExitThroughRoof=yes` the factory opens its roof for the unit, with `no` its door. Only the picture of the factory changes. The default is `yes` for types with `JumpJet=yes` or `BalloonHover=yes`.

## The end

| Key | Default | Effect |
|---|---|---|
| `Explodes.DuringBuildup` | `yes` | Whether a structure with `Explodes=yes` also explodes while it is built up or sold. `[General]` has the default. |
| `DestroyAnim.Random` | `yes` | Whether a vehicle has a random entry of `DestroyAnim`. With `no` and eight entries or more, its facing picks the entry. `[General]` has the default. |
| `Slaved.OwnerWhenMasterKilled` | `killer` | Who gets a slave when its miner is destroyed: `killer`, `master` for its old owner, or `neutral`. With `suicide` it dies. |
