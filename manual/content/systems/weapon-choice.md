---
title: Weapon choice, ammunition and overload
summary: "Phobos keys for the choice between two weapons, bursts, gattling weapons, reload times and overloaded mind controllers."
category: weapons-projectiles
keys:
  - AllowWeaponSelectAgainstWalls
  - Wall
  - NoSecondaryWeaponFallback
  - NoSecondaryWeaponFallback.AllowAA
  - RecountBurst
  - BerzerkTargeting
  - RateDown.Delay
  - RateDown.Reset
  - RateDown.Cover.Value
  - RateDown
  - RateDown.Cover.AmmoBelow
  - NoRearm.UnderEMP
  - NoRearm.Temporal
  - NoReload.UnderEMP
  - NoReload.Temporal
  - VeteranReload
  - VeteranAbilities
  - EliteAbilities
  - VeteranEmptyReload
  - EmptyReload
  - VeteranRange
  - Ammo.Shared
  - Ammo.Shared.Group
  - InfiniteMindControl
  - Overload.Count
  - Overload.Damage
  - Overload.Frames
  - Overload.DeathSound
  - MasterMindOverloadDeathSound
  - Overload.ParticleSys
  - DefaultSparkSystem
  - Overload.ParticleSysCount
related:
  - type: system
    id: weapon-firing
  - type: system
    id: gattling-weapons
---

These keys go in the section of the object unless the table names another. They follow the Phobos documentation.

## Choice of weapon

| Key | Default | Effect |
|---|---|---|
| `AllowWeaponSelectAgainstWalls` | `no` | The second weapon fires at walls when only its warhead has `Wall=yes`. Also in `[CombatDamage]`. |
| `NoSecondaryWeaponFallback` | `no` | The second weapon does not step in for a first one that cannot fire at the target. |
| `NoSecondaryWeaponFallback.AllowAA` | `no` | It still does so against targets in the air, for a first weapon that only reaches the ground. |
| `RecountBurst` | `no` | A burst that was broken off does not go on with another weapon, or after a pause as long as the weapon's `ROF` and no shorter than 30 frames. Also in `[General]`. |
| `BerzerkTargeting` in `[CombatDamage]` | `all` | The houses that a berserk object fires at, seen from its own: `none`, `owner`, `allies`, `team`, `enemies`, `neutral` or `all`. |

## Gattling weapons

| Key | Default | Effect |
|---|---|---|
| `RateDown.Delay` | `0` | Frames without fire before the weapon starts to slow down. |
| `RateDown.Reset` | `no` | The weapon is back at its first stage as soon as the object loses or changes its target. |
| `RateDown.Cover.Value` | `0` | Used in place of `RateDown` while the object has no more ammunition than `RateDown.Cover.AmmoBelow`. |
| `RateDown.Cover.AmmoBelow` | not set | See above. Unlimited ammunition counts as `-1`. While the key is not set, `RateDown.Cover.Value` is never used. |

## Reload

| Key | Default | Effect |
|---|---|---|
| `NoRearm.UnderEMP`, `NoRearm.Temporal` | `no` | The time between two shots does not run while the object is under an EMP, or held by a temporal weapon. Also in `[General]`. |
| `NoReload.UnderEMP`, `NoReload.Temporal` | `no` | The same for the reload of ammunition. Also in `[General]`. |
| `VeteranReload` | `1.0` | Multiplies the reload time of an object with `RELOAD` in `VeteranAbilities` or `EliteAbilities`. Also in `[General]`. |
| `VeteranEmptyReload` | | The same for `EmptyReload` and the ability `EMPTY_RELOAD`. Without it `VeteranReload` counts. Also in `[General]`. |
| `VeteranRange` | `1.0` | Multiplies the range of its weapons with the ability `RANGE`. Also in `[General]`. |
| `Ammo.Shared` | `no` | An open transport with ammunition gives it to its passengers. Both need the key. |
| `Ammo.Shared.Group` | `-1` | The transport only gives to passengers with the same number. With `-1` it gives to all of them. |

## Overloaded mind controllers

These keys are for an object whose weapon has `InfiniteMindControl=yes`. Without them the keys with the same name and no dot in `[CombatDamage]` count.

| Key | Default | Effect |
|---|---|---|
| `Overload.Count` | | List. The most units for each step. |
| `Overload.Damage` | | List. The damage at each step. A list that is too short goes on with its last number. |
| `Overload.Frames` | | List. The frames between two times of damage at each step. |
| `Overload.DeathSound` | | The sound when the object dies of it, in place of `MasterMindOverloadDeathSound`. |
| `Overload.ParticleSys` | | The sparks, in place of `DefaultSparkSystem`. |
| `Overload.ParticleSysCount` | `5` | How many of them. Also in `[CombatDamage]`. |
