---
title: How units are drawn
summary: "Phobos keys for the sequences, wakes, pips, turrets and shadows of units."
category: units-movement
keys:
  - NotHuman.RandomDeathSequence
  - OnlyUseLandSequences
  - SecondaryFireSequenceLandOnly
  - DisguiseBlinkingVisibility
  - Wake
  - Wake.Grapple
  - Wake.Sinking
  - MakesWake
  - WalkLocomotorMakesWake
  - DriveLocomotorMakesWake
  - HoverLocomotorMakesWake
  - ShipLocomotorMakesWake
  - Pips.Generic.Size
  - Pips.Generic.Buildings.Size
  - Pips.Ammo.Size
  - Pips.Ammo.Buildings.Size
  - Pips.Tiberiums.EmptyFrame
  - Pips.Tiberiums.Frames
  - Pips.Tiberiums.DisplayOrder
  - Pips.Tiberiums.WeedFrame
  - Pips.Tiberiums.WeedEmptyFrame
  - AmmoPipFrame
  - EmptyAmmoPipFrame
  - AmmoPipWrapStartFrame
  - AmmoPipSize
  - AmmoPipOffset
  - ShowSpawnsPips
  - SpawnsPipFrame
  - EmptySpawnsPipFrame
  - SpawnsPipSize
  - SpawnsPipOffset
  - DrawInsignia.OnlyOnSelected
  - DrawInsignia.AdjustPos.Infantry
  - DrawInsignia.AdjustPos.Units
  - DrawInsignia.AdjustPos.Buildings
  - DrawInsignia.AdjustPos.BuildingsAnchor
  - DrawInsignia.UsePixelSelectionBracketDelta
  - AirstrikeLineColor
  - OreGathering.Anims
  - OreGathering.FramesPerDir
  - OreGathering.Tiberiums
  - WaterImage.ConditionYellow
  - WaterImage.ConditionRed
  - FireUp.ResetInRetarget
  - JumpjetTilt
  - JumpjetTilt.ForwardAccelFactor
  - JumpjetTilt.ForwardSpeedFactor
  - JumpjetTilt.SidewaysRotationFactor
  - JumpjetTilt.SidewaysSpeedFactor
  - ExtraTurretCount
  - ExtraBarrelCount
  - BarrelOffset
  - BarrelOverTurret
  - BurstPerTurret
  - DrawTurretShadow
  - TurretShadow
  - ShadowIndices
  - ShadowIndex.Frame
  - ShadowIndices.Frame
  - AirShadowBaseScale
  - HeightShadowScaling
  - HeightShadowScaling.MinScale
  - ShadowSizeCharacteristicHeight
---

These keys of Phobos change how soldiers, vehicles, aircraft and structures look. Without them everything is drawn as in Yuri's Revenge. `[General]` or `[AudioVisual]` has the default of a key that both it and a type can set. Keys of sequences, turrets and voxels are in `artmd.ini`.

## Soldiers and disguises

| Key | Default | Effect |
| --- | --- | --- |
| `NotHuman.RandomDeathSequence` | `no` | Whether a `NotHuman=yes` soldier dies with a random one of its five death sequences. |
| `OnlyUseLandSequences` | `no` | Whether a soldier that swims keeps its land sequences in water. |
| `SecondaryFireSequenceLandOnly` | `no`, and `yes` with `PhobosRules=yes` | Whether a swimming soldier fires its second weapon with its swimming attack, not with `SecondaryFire`. |
| `DisguiseBlinkingVisibility` | `owner` | The houses that see a disguised object change between its disguise and itself. |

## Wakes

| Key | Default | Effect |
| --- | --- | --- |
| `Wake` | `Wake` in `[General]` | The animation behind the object as it moves on water. |
| `Wake.Grapple` | `Wake` of the type | The animation around the object while a squid holds it. |
| `Wake.Sinking` | `Wake` of the type | The animation around the object as it sinks. |
| `MakesWake` | the value of its locomotor in `[AudioVisual]` | Whether the object leaves a wake as it moves on water. |
| `WalkLocomotorMakesWake` | `no` | Whether units that walk leave a wake on water. |
| `DriveLocomotorMakesWake` | `yes` | Whether units that drive leave a wake on water. |
| `HoverLocomotorMakesWake` | `yes` | Whether units that hover leave a wake on water. |
| `ShipLocomotorMakesWake` | `yes` | Whether ships leave a wake on water. |

## Pips and insignia

| Key | Default | Effect |
| --- | --- | --- |
| `Pips.Generic.Size` | `4,0` | The step in pixels from one to the next of the pips of a unit. |
| `Pips.Generic.Buildings.Size` | `4,2` | The step in pixels from one to the next of the pips of a structure. |
| `Pips.Ammo.Size` | `4,0` | The step in pixels from one to the next of the ammunition pips of a unit. |
| `Pips.Ammo.Buildings.Size` | `4,2` | The step in pixels from one to the next of the ammunition pips of a structure. |
| `Pips.Tiberiums.EmptyFrame` | `0` | The frame of an ore pip that is empty. |
| `Pips.Tiberiums.Frames` | `2`, and `5` for gems | The frame of the pips of each kind of ore. |
| `Pips.Tiberiums.DisplayOrder` | as the game draws them, and `0,2,3,1` with `PhobosRules=yes` | The order of the kinds of ore in a row of pips. |
| `Pips.Tiberiums.WeedFrame` | `1` | The frame of a pip with weeds. |
| `Pips.Tiberiums.WeedEmptyFrame` | `0` | The frame of an empty weed pip. |
| `AmmoPipFrame` | `13` | The frame of `PIPS2.SHP` for a shot the object has. |
| `EmptyAmmoPipFrame` | none | The frame of `PIPS2.SHP` for a shot it has used. Without the key no pip is drawn for it. |
| `AmmoPipWrapStartFrame` | `14` | The first frame of the pips with `PipWrap`. |
| `AmmoPipSize` | `Pips.Ammo.Size` | The step in pixels from one ammunition pip to the next. |
| `AmmoPipOffset` | `0,0` | How far the ammunition pips are moved, in pixels. |
| `ShowSpawnsPips` | `yes` | Whether the object shows a pip for each spawned aircraft or missile. |
| `SpawnsPipFrame` | `1` | The frame of the pip of a spawn that is ready. |
| `EmptySpawnsPipFrame` | `0` | The frame of the pip of a spawn that is away. |
| `SpawnsPipSize` | `Pips.Generic.Size` | The step in pixels from one spawn pip to the next. |
| `SpawnsPipOffset` | `0,0` | How far the spawn pips are moved, in pixels. |
| `DrawInsignia.OnlyOnSelected` | `no` | Whether only selected objects show their rank. |
| `DrawInsignia.AdjustPos.Infantry` | the place the game gives it | The place of the rank insignia of a soldier, in pixels from the middle of the object. |
| `DrawInsignia.AdjustPos.Units` | the place the game gives it | The place of the rank insignia of a vehicle or an aircraft, in pixels from the middle of the object. |
| `DrawInsignia.AdjustPos.Buildings` | the place the game gives it | The place of the rank insignia of a structure, in pixels from the middle of the object. |
| `DrawInsignia.AdjustPos.BuildingsAnchor` | none | The corner of the box of a structure that `DrawInsignia.AdjustPos.Buildings` counts from: `Top`, `LeftTop`, `LeftBottom`, `Bottom`, `RightBottom` or `RightTop`. |
| `DrawInsignia.UsePixelSelectionBracketDelta` | `no` | Whether the insignia moves with `PixelSelectionBracketDelta` of the type. |

## Vehicles

| Key | Default | Effect |
| --- | --- | --- |
| `AirstrikeLineColor` | `255,0,0` | The color of the line from an airstrike designator to its target. |
| `OreGathering.Anims` | the sparkles of the game | The animations in front of the harvester while it gathers. |
| `OreGathering.FramesPerDir` | `15` | The frames of each of the eight facings in each entry of `OreGathering.Anims`. |
| `OreGathering.Tiberiums` | the first entry for every kind | The kind of ore each entry of `OreGathering.Anims` is for. With a kind that is not listed the sparkles are those of the game. |
| `WaterImage.ConditionYellow` | none | The type a vehicle on water is drawn as at or below `ConditionYellow`. |
| `WaterImage.ConditionRed` | `WaterImage.ConditionYellow` | The type a vehicle on water is drawn as at or below `ConditionRed`. |
| `FireUp.ResetInRetarget` | `yes` | Whether a vehicle with `FireUp` starts its firing sequence again when it gets another target. With `no` it does so only when that target is out of range. |
| `JumpjetTilt` | `no` | Whether a flying vehicle leans forward as it moves and sideways as it turns. |
| `JumpjetTilt.ForwardAccelFactor` | `1.0` | How much the acceleration adds to the forward lean. |
| `JumpjetTilt.ForwardSpeedFactor` | `1.0` | How much the speed adds to the forward lean. |
| `JumpjetTilt.SidewaysRotationFactor` | `1.0` | How much the turn adds to the sideways lean. |
| `JumpjetTilt.SidewaysSpeedFactor` | `1.0` | How much the speed adds to the sideways lean. |

## Turrets, barrels and shadows

| Key | Default | Effect |
| --- | --- | --- |
| `ExtraTurretCount` | `0` | The number of turrets of a voxel vehicle beside its own. |
| `ExtraTurretOffset<n>` | `0,0,0` | The place of an extra turret, from 0: leptons forward, to the left and up from the middle of the vehicle. |
| `ExtraBarrelCount` | `0` | The number of barrels of each turret beside the first. |
| `ExtraBarrelOffset<n>` | `0` | How far an extra barrel, from 0, is to the left of the middle of its turret, in leptons. |
| `BarrelOffset` | `0` | How far the first barrel is to the left of the middle of its turret, in leptons. |
| `BarrelOverTurret` | by the facing of the turret | Whether the barrels are drawn over the turret. |
| `BurstPerTurret` | `0` | The shots of a burst each turret fires before the next one goes on. With `0` all shots come from the vehicle's own turret. |
| `DrawTurretShadow` | `no` | Whether the turrets of voxel vehicles have shadows. |
| `TurretShadow` | `DrawTurretShadow` in `[AudioVisual]` | Whether the turrets of the vehicle have shadows. |
| `ShadowIndices` | `ShadowIndex` | The sections of a voxel that cast its shadow. |
| `ShadowIndex.Frame` | `0` | The frame of the HVA file in which `ShadowIndex` casts its shadow. `-1` is the frame that is shown. |
| `ShadowIndices.Frame` | `-1` | The frame of the HVA file for each section of `ShadowIndices`. `-1` is the frame that is shown. |
| `AirShadowBaseScale` | `0.5` with `PhobosRules=yes`, otherwise `1.0` | The size of the shadow of a `ConsideredAircraft=yes` voxel. |
| `HeightShadowScaling` | `no` | Whether the shadow of a voxel in the air gets smaller with its height. |
| `HeightShadowScaling.MinScale` | `0.0` | The smallest size of a shadow with `HeightShadowScaling=yes`. |
| `ShadowSizeCharacteristicHeight` | the height the type flies at | The height in leptons at which a shadow has the size `AirShadowBaseScale`. |
