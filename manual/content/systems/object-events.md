---
title: Promotion, cloak, sale and deploy keys
summary: "Phobos keys for what an object shows, says and leaves behind, and for the types that answer the deploy order."
category: units-movement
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

## Creation, sale and death

| Key | Default | Effect |
|---|---|---|
| `VoiceCreated` | | Sound as the object leaves its factory. |
| `IsVoiceCreatedGlobal` in `[AudioVisual]` | `no` | Its owner hears the sound everywhere, and it replaces the announcement of a new unit. |
| `EVA.Sold` | | Announcement for the sale of the object. |
| `SellSound` | | Sound of its sale, in place of the one in `[AudioVisual]`. |
| `DropCrate` | | Crate that the object leaves behind when it is destroyed, by the name of its effect. The Phobos trigger action for a dropped crate overrides it. |
| `IgnoreForBaseCenter` | `no` | The structure does not count for the centre of its owner's base. |

## Deploy order

| Key | Default | Effect |
|---|---|---|
| `LowDeployPriority` | `no` | The object does not take the deploy order while an object without the key is selected with it. |
| `HighDeployPriority` | `no` | While the object is selected, those without the key do not take the order. |
| `DeployForbidTypes` | | The object does not take the order while an object of these types is selected with it. |

`PriorityDeployFiltering=no` in `[Options]` of `RA2MD.INI` sends the order to every selected object.
