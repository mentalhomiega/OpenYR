---
title: Weapon choice and targets
summary: "Phobos keys for units with many weapons, for what they do without ammunition, and for how they keep a target and turn to it."
category: weapons-projectiles
keys:
  - MultiWeapon.SelectCount
  - MultiWeapon.IsSecondary
  - KeepTargetOnMove
  - KeepTargetOnMove.Weapon
  - KeepTargetOnMove.NoMorePursuit
  - KeepTargetOnMove.ExtraDistance
  - DefaultToGuardArea.Modes
  - DefaultToGuardArea.AIModes
  - AllowAirstrike
  - AirstrikeTargets
  - NoTurret.TrackTarget
  - TurretResponse
  - NoAmmoWeapons
  - NoAmmoWeapons.IgnoreNeverUse
  - MultiWeapon
related:
  - type: system
    id: weapon-firing
---

These keys go in the section of a unit, unless the table names another one. They follow the Phobos documentation.

## Many weapons

With `MultiWeapon=yes`, a type has the weapons `Weapon1` to `Weapon<WeaponCount>` and their elite versions without a turret for each, and picks one of them for each target. It takes the first weapon that can be used against the target.

| Key | Default | Effect |
|---|---|---|
| `MultiWeapon.SelectCount` | `2` | How many of the weapons take part in the choice. The others are left for keys that name a slot. |
| `MultiWeapon.IsSecondary` | every slot but the first | The slots that count as second weapons, for the sequences of a soldier and for keys about the secondary weapon. |
| `VoiceWeapon<n>Attack` | `VoiceAttack` | The reply when the unit is sent to attack with that weapon. |
| `VoiceEliteWeapon<n>Attack` | `VoiceWeapon<n>Attack` | The reply of an elite unit. |

## Without ammunition

A type that has no more than `NoAmmoAmount` shots left tries the slots of `NoAmmoWeapons`, first to last, and takes the first one that can be used against the target. If there is none, `NoAmmoWeapon` applies. With `NoAmmoWeapons.IgnoreNeverUse=no`, weapons with `NeverUse=yes` are left out.

## Targets

| Key | Default | Effect |
|---|---|---|
| `KeepTargetOnMove` | `no` | A vehicle that is sent elsewhere goes on firing at its target for as long as its weapon reaches it. |
| `KeepTargetOnMove.Weapon` | the one it would pick | The weapon slot that has to reach the target. |
| `KeepTargetOnMove.NoMorePursuit` | `yes` | The vehicle does not follow the target when the move is over. |
| `KeepTargetOnMove.ExtraDistance` | `0` | How much farther than its range the target can be, in cells. |
| `DefaultToGuardArea.Modes` | every slot | The weapon slots with which a `Gunner=yes` vehicle with `DefaultToGuardArea=yes` guards an area. |
| `DefaultToGuardArea.AIModes` | every slot | The same for a computer player. |
| `AllowAirstrike` | `CanC4` for a structure | Whether the object can be marked for an airstrike. |
| `AirstrikeTargets` | `buildings` | In the section of an `Airstrike=yes` warhead: the kinds of object that can be marked. |

## Turning

| Key | Default | Effect |
|---|---|---|
| `NoTurret.TrackTarget` | `no` | A vehicle without a turret turns to its target while its weapon reloads. `[General]` has the default. |
| `TurretResponse` | `yes` | With `no`, the turret stays where it is when the target is gone. |
