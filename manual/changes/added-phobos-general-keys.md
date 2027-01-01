---
title: Support the general keys of Phobos
category: feature
release: 0.2.0
targets:
- type: key
  id: AIFireSale
  effect: added
- type: key
  id: AIFireSaleDelay
  effect: added
- type: key
  id: AIAllToHunt
  effect: added
- type: key
  id: GatherWhenMCVDeploy
  effect: added
- type: key
  id: KeepAlive.Infantry
  effect: added
- type: key
  id: KeepAlive.Units
  effect: added
- type: key
  id: KeepAlive.Aircraft
  effect: added
- type: key
  id: KeepAlive.Buildings
  effect: added
- type: key
  id: KeepAlive.Defenses
  effect: added
- type: key
  id: CrateOnlyOnLand
  effect: added
- type: key
  id: UnitCrateVehicleCap
  effect: added
- type: key
  id: FreeMCV.CreditsThreshold
  effect: added
- type: key
  id: Storage.TiberiumIndex
  effect: added
- type: key
  id: FixRepairStepCost
  effect: added
- type: key
  id: AllowBeaconHotKeyInSinglePlayer
  effect: added
- type: key
  id: AutoRemoveEarliestBeacon
  effect: added
- type: key
  id: AdjacentWallDamage
  effect: added
- type: key
  id: Warhead.PreventScatter
  effect: added
- type: key
  id: AutoTarget.InsignificantWhenMindControlled
  effect: added
- type: key
  id: AllowBerzerkOnAllies
  effect: added
- type: key
  id: BerzerkMission
  effect: added
- type: key
  id: IvanBombAttachToCenter
  effect: added
- type: key
  id: VeteranDefenses
  effect: added
- type: key
  id: AircraftLevelLightMultiplier
  effect: added
- type: key
  id: JumpjetLevelLightMultiplier
  effect: added
- type: key
  id: VoxelLightSource
  effect: added
- type: key
  id: UseFixedVoxelLighting
  effect: added
- type: key
  id: IronCurtain.ExtraTintIntensity
  effect: added
- type: key
  id: ForceShield.ExtraTintIntensity
  effect: added
- type: key
  id: ColorAddUse8BitRGB
  effect: added
- type: key
  id: AnimRemapDefaultColorScheme
  effect: added
- type: key
  id: Anim.ShouldUseCellDrawer
  effect: added
- type: key
  id: PoseDir.Production
  effect: added
- type: key
  id: PoseDir.Field
  effect: added
- type: key
  id: ChronoSparkleDisplayDelay
  effect: added
- type: key
  id: ChronoSparkleBuildingDisplayPositions
  effect: added
- type: key
  id: Temporal.KillPoweredAnim
  effect: added
- type: key
  id: ArtImageSwap
  effect: added
- type: key
  id: AdjustTargetCoordsOnRotation
  effect: added
- type: key
  id: Gas.MaxDriftSpeed
  effect: added
- type: key
  id: FreeMCV
  effect: changed
- type: system
  id: phobos-general-keys
  effect: added
credit: [MentalHomiega]
---

The rules can now set what Phobos makes of the game as a whole. A computer player that is finished can wait before it sells its base or keep its units at home. Crates can stay on land, and the limits for vehicles and construction vehicles from crates are keys. Beacons can work without other players. Berserk units, walls, scattering units and Ivan bombs follow keys of `[CombatDamage]`. Light on voxels and aircraft, tints, sparkles and the facing of new aircraft can be set too. [General keys of Phobos](/systems/phobos-general-keys/) lists them all.

`FreeMCV=no` in `[CrateRules]`, which had no effect before, now keeps crates from giving a construction vehicle.

The powered animations of a structure now go out while a temporal weapon holds it, as in Yuri's Revenge. `Temporal.KillPoweredAnim=no` keeps them.
