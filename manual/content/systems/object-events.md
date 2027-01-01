---
title: Promotion, cloak, teleport, sale and deploy keys
summary: "Phobos keys for what an object shows, says and leaves behind, and for the types that answer the deploy order."
category: units-movement
keys:
  - Promote.VeteranAnimation
  - Promote.EliteAnimation
  - CloakAnims
  - DecloakAnims
  - Cloak.KickOutParasite
  - UseDisguiseMovementSpeed
  - Image.ConditionYellow
  - Image.ConditionRed
  - ConditionYellow
  - ConditionRed
  - IronCurtain.Effect
  - ForceShield.Effect
  - Organic
  - IronCurtain.KillWarhead
  - ForceShield.KillWarhead
  - IronCurtain.EffectOnOrganics
  - ForceShield.EffectOnOrganics
  - IronCurtain.KillOrganicsWarhead
  - ForceShield.KillOrganicsWarhead
  - C4Warhead
  - WarpOutWeapon
  - WarpInWeapon
  - WarpInMinRangeWeapon
  - ChronoRangeMinimum
  - WarpInWeapon.UseDistanceAsDamage
  - VoiceCreated
  - IsVoiceCreatedGlobal
  - EVA.Sold
  - SellSound
  - DropCrate
  - IgnoreForBaseCenter
  - LowDeployPriority
  - HighDeployPriority
  - DeployForbidTypes
  - PriorityDeployFiltering
related:
  - type: system
    id: veterancy
  - type: system
    id: cloaking
  - type: system
    id: parasites
---

These keys go in the section of the object unless the table names another. They follow the Phobos documentation.

## Promotion and cloak

| Key | Default | Effect |
|---|---|---|
| `Promote.VeteranAnimation`, `Promote.EliteAnimation` | | Animations of which one plays at the object as it reaches the rank. A veteran without a list of its own shows the one for elites. Also in `[AudioVisual]`. |
| `CloakAnims`, `DecloakAnims` | | Animations of which one plays at the object as it starts to cloak or to appear. Also in `[AudioVisual]`. |
| `Cloak.KickOutParasite` | `yes` | The parasite inside is thrown out as the object cloaks. Also in `[General]`. |
| `UseDisguiseMovementSpeed` | `no` | A disguised object moves at the speed of the type it looks like. Also in `[General]`. |
| `Image.ConditionYellow`, `Image.ConditionRed` | | Aircraft types whose images an aircraft is drawn with once its health is down to `ConditionYellow` or `ConditionRed`. Without the second the first one stays. |

## Iron Curtain and force shield

| Key | Default | Effect |
|---|---|---|
| `IronCurtain.Effect`, `ForceShield.Effect` | | What the Iron Curtain or the force shield does to a soldier or a vehicle with `Organic=yes`: `kill`, `invulnerable` or `ignore`. |
| `IronCurtain.KillWarhead`, `ForceShield.KillWarhead` | | The warhead that kills it. |
| `IronCurtain.EffectOnOrganics`, `ForceShield.EffectOnOrganics` in `[CombatDamage]` | `kill` | The effect for types without a key. |
| `IronCurtain.KillOrganicsWarhead`, `ForceShield.KillOrganicsWarhead` in `[CombatDamage]` | `C4Warhead` | The warhead for types without a key. |

## Teleporting

The weapons go off at an object that teleports by itself, such as a Chrono Legionnaire, and do not apply to the Chronosphere.

| Key | Default | Effect |
|---|---|---|
| `WarpOutWeapon` | | Goes off where the object leaves. |
| `WarpInWeapon` | | Goes off where it lands. |
| `WarpInMinRangeWeapon` | | Takes the place of `WarpInWeapon` for a distance below `ChronoRangeMinimum`. |
| `WarpInWeapon.UseDistanceAsDamage` | `no` | The damage of both is the distance in whole cells. |

## Creation, sale and death

| Key | Default | Effect |
|---|---|---|
| `VoiceCreated` | | Sound as the object leaves its factory. |
| `IsVoiceCreatedGlobal` in `[AudioVisual]` | `no` | Its owner hears the sound everywhere, and it replaces the announcement of a new unit. |
| `EVA.Sold` | | Announcement for the sale of the object. |
| `SellSound` | | Sound of its sale, in place of the one in `[AudioVisual]`. |
| `DropCrate` | | Crate that the object leaves behind when it is destroyed, by the name of its effect. The Phobos trigger action for a dropped crate overrides it. |
| `IgnoreForBaseCenter` | `no` | The structure does not count for the center of its owner's base. |

## Deploy order

| Key | Default | Effect |
|---|---|---|
| `LowDeployPriority` | `no` | The object does not take the deploy order while an object without the key is selected with it. |
| `HighDeployPriority` | `no` | While the object is selected, those without the key do not take the order. |
| `DeployForbidTypes` | | The object does not take the order while an object of these types is selected with it. |

`PriorityDeployFiltering=no` in `[Options]` of `RA2MD.INI` sends the order to every selected object.
