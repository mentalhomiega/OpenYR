---
title: Sinking, crushing, tunnels and falls
summary: "Phobos keys for how units move, sink, crush what is in their way and come down."
category: units-movement
keys:
  - Sinkable
  - SinkSpeed
  - Sinkable.SquidGrab
  - HoverDrownable
  - Parasite.AllowWaterExit
  - CrushSlowdownMultiplier
  - SkipCrushSlowdown
  - TiltsWhenCrushes.Vehicles
  - TiltsWhenCrushes.Overlays
  - CrushForwardTiltPerFrame
  - CrushOverlayExtraForwardTilt
  - DamagedSpeed
  - ProneSpeed
  - SubterraneanHeight
  - SubterraneanSpeed
  - FallingDownDamage
  - FallingDownDamage.Water
  - FallingDownDamage.AllowEMP
  - CrashSpin.Multiplier
  - LandingAnim
  - FlyNoWobbles
  - JumpjetClimbPredictHeight
  - JumpjetClimbWithoutCutOut
  - JumpjetClimbIgnoreBuilding
  - JumpjetRotateOnCrash
  - ProneSpeed.Crawls
  - ProneSpeed.NoCrawls
  - DefaultLandingAnim
  - DefaultLandingAnim.Dropship
  - DefaultLandingAnim.Carryall
  - RotateOnCrash
related:
  - type: system
    id: aircraft-keys
---

These keys go in the section of a unit. They follow the Phobos documentation. An absent key takes its default from the section the table names, and without that the game behaves as it always did.

## Sinking

| Key | Default | Effect |
|---|---|---|
| `Sinkable` | as the game decides | Whether the unit sinks when it is destroyed on water. `[General]` has the default. |
| `SinkSpeed` | `5` | How many leptons it goes down each frame. `[General]` has the default. |
| `Sinkable.SquidGrab` | `yes` | Whether it sinks when a squid destroys it. With `no` it is removed at once. `[General]` has the default. |
| `HoverDrownable` | `yes` | Whether a hover unit that comes to a stop without power over water drowns. `[General]` has the default. |
| `Parasite.AllowWaterExit` | naval parasites only | Whether a parasite can leave its victim on water. `[General]` has the default. |

## Crushing

| Key | Default | Effect |
|---|---|---|
| `CrushSlowdownMultiplier` | `1.0` | The share of its speed that a `OmniCrusher=yes` vehicle keeps while it drives over something. `[General]` has the default. It works on vehicles with `Accelerates=yes`. |
| `SkipCrushSlowdown` | `no` | The vehicle does not slow down at all. `[General]` has the default. |
| `TiltsWhenCrushes.Vehicles` | `TiltsWhenCrushes` | Whether it tilts as it crushes a vehicle. |
| `TiltsWhenCrushes.Overlays` | `TiltsWhenCrushes` | Whether it tilts as it crushes a wall or fence. |
| `CrushForwardTiltPerFrame` | `-0.05` | How fast it tips forward, in radians each frame. |
| `CrushOverlayExtraForwardTilt` | `0.02` | A tilt added at the end of the crushing of a wall or fence. |

## Speed

| Key | Default | Effect |
|---|---|---|
| `DamagedSpeed` | `0.75` | The share of its speed a vehicle keeps below `ConditionYellow`. `[General]` has the default. |
| `ProneSpeed` | as the game decides | The share of its speed a soldier has while prone. `[General]` has `ProneSpeed.Crawls` and `ProneSpeed.NoCrawls`. |
| `SubterraneanHeight` | `-256` | How deep a subterranean unit travels, in leptons. `[General]` has the default. |
| `SubterraneanSpeed` | its own speed | How fast it travels there. `[General]` has the default. |

## Falling and landing

| Key | Default | Effect |
|---|---|---|
| `FallingDownDamage` | `1.0` | What an object loses when it falls to the ground. From 0 to 1 it is a share of its full strength, below zero a share of the strength it has left, above 1 a number of points. `[CombatDamage]` has the default. |
| `FallingDownDamage.Water` | `FallingDownDamage` | The same for a fall on water. |
| `FallingDownDamage.AllowEMP` | `yes` | Whether an object that fell because of an EMP takes that damage. `[CombatDamage]` has the default. |
| `CrashSpin.Multiplier` | `1.0` | How fast an aircraft spins when it is shot down. |
| `LandingAnim` | the game's | The animation where the unit lands. `[AudioVisual]` has `DefaultLandingAnim`, `DefaultLandingAnim.Dropship` and `DefaultLandingAnim.Carryall`. |
| `FlyNoWobbles` | `no` | The aircraft flies without bobbing up and down. `[AudioVisual]` has the default. |

## Jumpjets

| Key | Default | Effect |
|---|---|---|
| `JumpjetClimbPredictHeight` | `no` | In `[General]`: a jumpjet climbs for the highest cell up to five cells ahead. |
| `JumpjetClimbWithoutCutOut` | `no` | In `[General]`: a jumpjet does not stop to climb. |
| `JumpjetClimbIgnoreBuilding` | `no` | A jumpjet does not climb for structures. `[General]` has the default. |
| `JumpjetRotateOnCrash` | `yes` | A jumpjet spins as it crashes. `[JumpjetControls]` has the default as `RotateOnCrash`. |
