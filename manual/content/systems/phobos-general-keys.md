---
title: General keys of Phobos
summary: "Phobos keys for the whole game: computer players, crates, beacons, combat and the look of objects."
category: maps-scenarios
keys:
  - BalloonHoverPathingFix
  - ReadyToNextMission.MovingCheck
  - TimerBlinkColorScheme
  - UndeploysInto.Sellable
  - PowerSurplus.ScaleToDrainAmount
  - EnablePowerSurplus
  - TeamDelays
  - TeamDelays.DynamicType
  - SetRecruitableOnLiberate
  - AIChronoSphereSW
  - AIChronoWarpSW
  - AllowDeployControlledMCV
  - AIFireSale
  - AIAllToHunt
  - AIFireSaleDelay
  - GatherWhenMCVDeploy
  - KeepAlive
  - Insignificant
  - DontScore
  - KeepAlive.Infantry
  - KeepAlive.Units
  - KeepAlive.Aircraft
  - KeepAlive.Buildings
  - KeepAlive.Defenses
  - IsBaseDefense
  - CrateOnlyOnLand
  - UnitCrateVehicleCap
  - FreeMCV
  - FreeMCV.CreditsThreshold
  - Storage.TiberiumIndex
  - Refinery.UseStorage
  - FixRepairStepCost
  - AllowBeaconHotKeyInSinglePlayer
  - AutoRemoveEarliestBeacon
  - AdjacentWallDamage
  - Warhead.PreventScatter
  - PreventScatter
  - AutoTarget.InsignificantWhenMindControlled
  - AllowBerzerkOnAllies
  - BerzerkMission
  - IvanBombAttachToCenter
  - NoWobbles
  - Crash
  - JumpjetNoWobbles
  - JumpjetCrash
  - VeteranDefenses
  - VeteranBuildings
  - AircraftLevelLightMultiplier
  - JumpjetLevelLightMultiplier
  - VoxelLightSource
  - UseFixedVoxelLighting
  - IronCurtain.ExtraTintIntensity
  - ForceShield.ExtraTintIntensity
  - ColorAddUse8BitRGB
  - AnimRemapDefaultColorScheme
  - AltPalette
  - Anim.ShouldUseCellDrawer
  - ShouldUseCellDrawer
  - PoseDir.Production
  - PoseDir.Field
  - PoseDir
  - ChronoSparkleDisplayDelay
  - ChronoSparkleBuildingDisplayPositions
  - Temporal.KillPoweredAnim
  - ArtImageSwap
  - Image
  - AdjustTargetCoordsOnRotation
  - Gas.MaxDriftSpeed
  - CustomGS
  - CampaignDefaultGameSpeed
  - SaveVariablesOnScenarioEnd
related:
  - type: system
    id: phobos-scripting
  - type: system
    id: crates
---

These keys follow the Phobos documentation. They go in the sections of the rules that the tables name. Without them the game behaves as before.

## Computer players

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `TeamDelays.Count1` to `TeamDelays.Count8` | `[General]` | `TeamDelays` | Three frame counts, for hard, normal and easy: the time between two teams in a match with that many players. |
| `TeamDelays.DynamicType` | `[General]` | `startingpoint` | What is counted for them: the start positions of the map, all players, the living ones, or the allies or enemies of the house. |
| `SetRecruitableOnLiberate` | `[General]` | `-1` | `1` lets another team take a unit that its team lets go, `0` forbids it, `-1` leaves it. A team type can set its own. |
| `AIChronoSphereSW`, `AIChronoWarpSW` | `[General]` |  | The super weapons with which a team chronoshifts. |
| `AllowDeployControlledMCV` | `[General]` | `no` | `yes` lets a construction vehicle under mind control deploy. |
| `AIFireSale`, `AIAllToHunt` | `[General]` | `yes` | `no` keeps a computer player that has lost its means of production from selling its base, or from sending every unit to hunt. |
| `AIFireSaleDelay` | `[General]` | `0` | Frames between the moment the computer player would sell and the sale. |
| `GatherWhenMCVDeploy` | `[General]` | `yes` | `no` leaves the units of a computer player where they are when its base unit deploys. |

## Defeat

With any of these keys in the rules, they say which objects keep a player in the game when the types do not set [`KeepAlive`](/keys/keepalive/). A type with `Insignificant=yes` or `DontScore=yes` keeps nobody in the game.

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `KeepAlive.Infantry`, `KeepAlive.Units`, `KeepAlive.Aircraft` | `[General]` | `no` | Soldiers, vehicles and aircraft. |
| `KeepAlive.Buildings`, `KeepAlive.Defenses` | `[General]` | `yes` | Structures, and structures with `IsBaseDefense=yes`. |

## Crates and ore

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `CrateOnlyOnLand` | `[CrateRules]` | `no` | `yes` keeps crates off the water. |
| `UnitCrateVehicleCap` | `[CrateRules]` | `50` | A vehicle crate gives money to a house with more vehicles than this. Below `0` there is no limit. |
| [`FreeMCV`](/keys/freemcv/) | `[CrateRules]` | `yes` | `no` never turns a crate into a construction vehicle for a house without a base. |
| `FreeMCV.CreditsThreshold` | `[CrateRules]` | `1500` | The money such a house needs for it. |
| `Storage.TiberiumIndex` | `[General]` | `-1` | The ore type as which structures with `Refinery.UseStorage=yes` store every ore. `-1` stores each as its own type. |
| `FixRepairStepCost` | `[General]` | `no` | `yes` works out the price of a repair step with fractions, so that a whole repair costs its share of the price. |

## Beacons

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `AllowBeaconHotKeyInSinglePlayer` | `[General]` | `no` | `yes` allows beacons in campaign missions and skirmish games. |
| `AutoRemoveEarliestBeacon` | `[General]` | `no` | `yes` removes the oldest beacon of a player who places one more than allowed. |

## Combat

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `AdjacentWallDamage` | `[CombatDamage]` | `200` | Damage a wall section does to the sections beside it when it falls apart. |
| `Warhead.PreventScatter` | `[CombatDamage]` | `no` | `yes` keeps units that are hit from scattering. A warhead sets its own with `PreventScatter`. |
| `AutoTarget.InsignificantWhenMindControlled` | `[CombatDamage]` | `yes` | `no` spares mind-controlled objects with `Insignificant=yes`, which are automatic targets otherwise. |
| `AllowBerzerkOnAllies` | `[CombatDamage]` | `no` | `yes` lets berserk units attack their own side by choice, and not only what is nearest. |
| `BerzerkMission` | `[CombatDamage]` | `Hunt` | The mission a unit gets when it goes berserk. |
| `IvanBombAttachToCenter` | `[CombatDamage]` | `no` | `yes` puts an Ivan bomb at the center of what carries it. |
| `NoWobbles`, `Crash` | `[JumpjetControls]` | `no`, `5` | The defaults of `JumpjetNoWobbles` and `JumpjetCrash` for every type. |
| `VeteranDefenses` | country |  | Defenses that the country builds as veterans. Without the key they follow `VeteranBuildings`. |

## Looks

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `AircraftLevelLightMultiplier`, `JumpjetLevelLightMultiplier` | `[AudioVisual]` |  | How much of the light a map adds for each level of height an aircraft or a jumpjet takes. |
| `VoxelLightSource` | `[AudioVisual]` |  | Where the light of voxels comes from, as three numbers. |
| `UseFixedVoxelLighting` | `[AudioVisual]` | `no` | `yes` has the highlight of a voxel follow the light alone. |
| `IronCurtain.ExtraTintIntensity`, `ForceShield.ExtraTintIntensity` | `[AudioVisual]` | `0` | Brightness added to objects under these effects. A negative number darkens them. |
| `ColorAddUse8BitRGB` | `[AudioVisual]` | `no` | `yes` reads the colors of `[ColorAdd]` with parts from 0 to 255. |
| `AnimRemapDefaultColorScheme` | `[AudioVisual]` |  | The color scheme, by name, of an `AltPalette=yes` animation without an owner. The first of `[Colors]` when omitted. |
| `Anim.ShouldUseCellDrawer` | `[AudioVisual]` | `yes` | The `ShouldUseCellDrawer` of animation types that do not set it. |
| `PoseDir.Production`, `PoseDir.Field` | `[AudioVisual]` | `PoseDir` | The facing of an aircraft that leaves its factory, and of one that lands in the field. |
| `ChronoSparkleDisplayDelay` | `[General]` | `24` | Frames between two sparkles over an object that is being warped. |
| `ChronoSparkleBuildingDisplayPositions` | `[General]` | `occupantslots` | Where a structure shows them: `none`, or any of `building`, `occupants` and `occupantslots`. |
| `Temporal.KillPoweredAnim` | `[General]` | `yes` | `no` keeps the powered animations of a structure while it is being warped out. |
| `ArtImageSwap` | `[General]` | `no` | `yes` lets `Image` in the art section of a soldier, vehicle or aircraft name the file of its picture. |
| `AdjustTargetCoordsOnRotation` | particle system | `yes` | `no` keeps a stream of particles on its target while the firer turns. |
| `Gas.MaxDriftSpeed` | particle | `2` | The fastest sideways drift of a gas particle, in leptons a frame. |

## Game speed

These keys go in `[General]` and count in campaign missions and skirmish games. A speed is a number from `0` for the slowest to `6`.

| Key | Default | Effect |
| --- | --- | --- |
| `CustomGS` | `no` | `yes` takes the length of each frame from the keys below. |
| `CustomGS0.DefaultDelay` to `CustomGS6.DefaultDelay` | the speed itself | The speed at which the frames of that game speed run. |
| `CustomGS0.ChangeDelay` to `CustomGS6.ChangeDelay` | the speed itself | The speed of every so many frames. |
| `CustomGS0.ChangeInterval` to `CustomGS6.ChangeInterval` | `-1` | How many frames these are. `1` is every frame, and below it there are none. |

A frame at speed `5` takes 16 ms, and each speed below it 16 ms more. Speed `6` has no limit.

```ini title="rulesmd.ini"
[General]
CustomGS=yes
CustomGS4.ChangeInterval=2 ; every second frame
CustomGS4.ChangeDelay=3 ; takes 48 ms
CustomGS4.DefaultDelay=5 ; and the others 16 ms, which makes about 31 frames a second
```

The player's settings file can hold `CampaignDefaultGameSpeed` in its `[Phobos]` section: the speed, counted the same way, at which each campaign mission starts. Without it a mission starts at the player's own speed.

## For mod makers

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `SaveVariablesOnScenarioEnd` | `[General]` | `no` | `yes` writes the local variables of a map to `locals.ini` and the global ones to `globals.ini` in the user folder when it is won or lost. |

The commands [Display Damage Numbers](/commands/display-damage-numbers/), [Dump ObjectInfo](/commands/dump-objectinfo/), [Save Variables to File](/commands/save-variables-to-file/) and [FrameByFrame](/commands/framebyframe/) help with the making of a mod or a map.

## Orders, power, sales and timers

| Key | Default | Effect |
|---|---|---|
| `ReadyToNextMission.MovingCheck` in `[General]` | `no` for Phobos rules, otherwise `yes` | An order waits for the end of the current move. |
| `BalloonHoverPathingFix` in `[General]` | `no` | A `BalloonHover` unit in the air passes over every cell, whatever stands there. |
| `EnablePowerSurplus` in `[AI]` | `no` | A computer player builds for the surplus in `PowerSurplus`. |
| `PowerSurplus.ScaleToDrainAmount` in `[AI]` | `0` | `PowerSurplus` counts once for each such amount of drain. |
| `UndeploysInto.Sellable` on a structure | `no` | The structure is sold for its price and does not pack up. |
| `TimerBlinkColorScheme` in `[AudioVisual]` | none | The color scheme that a timer blinks in. |
