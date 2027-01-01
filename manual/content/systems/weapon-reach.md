---
title: Weapon reach and strafing runs
summary: "Phobos keys that change a weapon's range while objects move or fire, keep a firer at a distance, and set how aircraft strafe."
category: weapons-projectiles
keys:
  - ExtraRange.TargetMoving
  - ExtraRange.TargetMoving.CloseRangeOnly
  - CloseRange
  - ExtraRange.FirerMoving
  - ExtraRange.Prefiring
  - ExtraRange.Prefiring.IncludeBurst
  - CylinderRangefinding
  - KeepRange
  - KeepRange.AllowPlayer
  - KeepRange.AllowAI
  - KeepRange.EarlyStopFrame
  - OmniFire.TurnToTarget
  - OmniFire
  - Strafing.Shots
  - Strafing
  - Trajectory
  - Strafing.SimulateBurst
  - Burst
  - Strafing.UseAmmoPerShot
  - Strafing.TargetCell
  - Strafing.EndDelay
  - KickOutPassengers
  - AircraftWeapon.KickOutPassengers
related:
  - type: system
    id: weapon-firing
  - type: system
    id: aircraft-operations
---

These keys go in a weapon's section. They follow the Phobos documentation. A key marked with a default of `[General]` can also be set there, for all weapons that do not set it.

## Extra range

| Key | Default | Effect |
|---|---|---|
| `ExtraRange.TargetMoving` | `[General]`, `0` | Cells added while the target moves. With `ExtraRange.TargetMoving.CloseRangeOnly=yes` in `[General]`, the general value is for firers with `CloseRange=yes` only. |
| `ExtraRange.FirerMoving` | `[General]`, `0` | Cells added while the firer moves. |
| `ExtraRange.Prefiring` | `[General]`, `0` | Cells added once the firer has begun to fire, so that a target on its way out of range is still hit. |
| `ExtraRange.Prefiring.IncludeBurst` | `[General]`, `yes` | The pauses within a burst count as firing. |
| `CylinderRangefinding` | `[General]`, `no` | The range is measured on the ground, without the difference in height. |

## Keeping a distance

`KeepRange` is a distance in cells that a soldier or vehicle keeps from its target while it reloads. With a positive number it stays at least that far away. With a negative number it comes at least that close.

| Key | Default | Effect |
|---|---|---|
| `KeepRange.AllowPlayer` | `[General]`, `no` | The key works for human players. |
| `KeepRange.AllowAI` | `[General]`, `no` | The key works for computer players. |
| `KeepRange.EarlyStopFrame` | `[General]`, `0` | The firer stops keeping its distance this many frames before it has reloaded. |

`OmniFire.TurnToTarget=yes`, also in `[General]`, makes a vehicle without a turret turn to its target although its `OmniFire=yes` weapon fires in every direction.

## Strafing runs

[`Strafing.Shots`](/keys/strafing.shots/) sets the number of shots in a run.

| Key | Default | Effect |
|---|---|---|
| `Strafing` | set by the projectile | Aircraft attack with this weapon in strafing runs. By default they do with a visible projectile that has `ROT=1` or less and no `Trajectory`. |
| `Strafing.SimulateBurst` | `[General]`, `no` | The shots leave the left and the right side in turn. For weapons without a `Burst`. |
| `Strafing.UseAmmoPerShot` | `[General]`, `no` | Each shot uses one point of ammo, and the run ends with the last one. Otherwise a run uses one point. |
| `Strafing.TargetCell` | `[General]`, `no` | After the first shot the run goes on against the target's cell, even when the target is gone. |
| `Strafing.EndDelay` | the time to fly the range and four cells | Frames after the last shot before the aircraft turns. |
| `KickOutPassengers` | `yes` | An aircraft with passengers drops them in place of firing. `AircraftWeapon.KickOutPassengers` in `[General]` is the default for all weapons. |
