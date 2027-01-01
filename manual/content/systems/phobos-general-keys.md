---
title: General keys of Phobos
summary: "Phobos keys for the whole game: computer players, crates, beacons, combat and the look of objects."
category: maps-scenarios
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
| `IvanBombAttachToCenter` | `[CombatDamage]` | `no` | `yes` puts an Ivan bomb at the centre of what carries it. |
| `NoWobbles`, `Crash` | `[JumpjetControls]` | `no`, `5` | The defaults of `JumpjetNoWobbles` and `JumpjetCrash` for every type. |
| `VeteranDefenses` | country |  | Defenses that the country builds as veterans. Without the key they follow `VeteranBuildings`. |

## Looks

| Key | Section | Default | Effect |
| --- | --- | --- | --- |
| `AircraftLevelLightMultiplier`, `JumpjetLevelLightMultiplier` | `[AudioVisual]` |  | How much of the light a map adds for each level of height an aircraft or a jumpjet takes. |
| `VoxelLightSource` | `[AudioVisual]` |  | Where the light of voxels comes from, as three numbers. |
| `UseFixedVoxelLighting` | `[AudioVisual]` | `no` | `yes` has the highlight of a voxel follow the light alone. |
| `IronCurtain.ExtraTintIntensity`, `ForceShield.ExtraTintIntensity` | `[AudioVisual]` | `0` | Brightness added to objects under these effects. A negative number darkens them. |
| `ColorAddUse8BitRGB` | `[AudioVisual]` | `no` | `yes` reads the colours of `[ColorAdd]` with parts from 0 to 255. |
| `AnimRemapDefaultColorScheme` | `[AudioVisual]` |  | The colour scheme, by name, of an `AltPalette=yes` animation without an owner. The first of `[Colors]` when omitted. |
| `Anim.ShouldUseCellDrawer` | `[AudioVisual]` | `yes` | The `ShouldUseCellDrawer` of animation types that do not set it. |
| `PoseDir.Production`, `PoseDir.Field` | `[AudioVisual]` | `PoseDir` | The facing of an aircraft that leaves its factory, and of one that lands in the field. |
| `ChronoSparkleDisplayDelay` | `[General]` | `24` | Frames between two sparkles over an object that is being warped. |
| `ChronoSparkleBuildingDisplayPositions` | `[General]` | `occupantslots` | Where a structure shows them: `none`, or any of `building`, `occupants` and `occupantslots`. |
| `Temporal.KillPoweredAnim` | `[General]` | `yes` | `no` keeps the powered animations of a structure while it is being warped out. |
| `ArtImageSwap` | `[General]` | `no` | `yes` lets `Image` in the art section of a soldier, vehicle or aircraft name the file of its picture. |
| `AdjustTargetCoordsOnRotation` | particle system | `yes` | `no` keeps a stream of particles on its target while the firer turns. |
| `Gas.MaxDriftSpeed` | particle | `2` | The fastest sideways drift of a gas particle, in leptons a frame. |
