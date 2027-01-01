---
title: What a weapon may be fired at
summary: "Phobos keys that limit a weapon to targets with a certain health, rank or state, and keys that change which targets objects pick."
category: weapons-projectiles
keys:
  - AIAirTargetingFix
  - FallingDownTargetingFix
  - AAOnly
  - AU
  - CanTarget
  - CanTargetHouses
  - CanTarget.MaxHealth
  - CanTarget.MinHealth
  - CanTargetVeterancy
  - CanTarget.DriverKilled
  - CanTarget.IronCurtained
  - CanTargetAI.IronCurtained
  - KillDriver
  - AutoTarget.IronCurtained
  - AttackNoThreatBuildings
  - AttackFriendlies
  - AttackCursorOnFriendlies
  - Abductor.ChangeOwner.ResetDriverKilled
  - Abductor.ChangeOwner
  - MultiplayPassive
  - Abductor.ChangeOwner.IgnoreDriverKilled
  - IvanBomb.Visibility
  - BombSight
  - IvanIconVisibility
related:
  - type: system
    id: target-selection
  - type: system
    id: weapon-beams
  - type: system
    id: ivan-bombs
---

These keys go in a weapon's section. They follow the Phobos documentation. [`CanTarget`](/keys/cantarget--weapontype/) and [`CanTargetHouses`](/keys/cantargethouses--weapontype/) limit the kind and the owner of a target.

## Allowed targets

| Key | Default | Effect |
|---|---|---|
| `CanTarget.MaxHealth` | `1.0` | The most health a target may have, as a share of its strength. |
| `CanTarget.MinHealth` | `0.0` | A target must have more health than this. |
| `CanTargetVeterancy` | `all` | The ranks a target may have: a list of `rookie`, `veteran`, `elite`, `all` or `none`. |
| `CanTarget.DriverKilled` | `yes` | With `no`, the weapon is not for vehicles whose driver was killed. |
| `CanTarget.IronCurtained` | `[CombatDamage]` | The weapon can be fired at objects under the Iron Curtain. In `[CombatDamage]`, `CanTarget.IronCurtained` is for human players and `yes` by default, and `CanTargetAI.IronCurtained` is for computer players and `no` by default. |

A vehicle counts as driverless from the time a `KillDriver` warhead or a trigger takes its driver until a soldier gets in.

## Targets picked without an order

| Key | Default | Effect |
|---|---|---|
| `AutoTarget.IronCurtained` | `[CombatDamage]`, `yes` | Objects of human players fire at objects under the Iron Curtain on their own. |
| `AttackNoThreatBuildings` | `no` for human players, `yes` for computer players | Objects fire on their own at structures that cannot hurt them. |
| `AttackFriendlies` | the object's [`AttackFriendlies`](/keys/attackfriendlies/) | Objects fire at allies with this weapon. |
| `AttackCursorOnFriendlies` | the object's [`AttackCursorOnFriendlies`](/keys/attackcursoronfriendlies/) | The attack cursor shows over allies. |

## Abducted vehicles

| Key | Default | Effect |
|---|---|---|
| `Abductor.ChangeOwner.ResetDriverKilled` | `yes` | A driverless vehicle that changes its owner with `Abductor.ChangeOwner=yes` has a driver again, unless the new owner's country has `MultiplayPassive=yes`. |
| `Abductor.ChangeOwner.IgnoreDriverKilled` | `no` | A driverless vehicle keeps its owner. |

## Ivan bombs

`IvanBomb.Visibility` lists the houses that see the icon of the bomb, as seen from the house that planted it: `owner`, `allies`, `enemies`, `all`, `none` and the other names of [`CanTargetHouses`](/keys/cantargethouses--weapontype/). An object with `BombSight` shows bombs in its sight to the houses listed, as seen from its own house. `IvanIconVisibility` in `[AudioVisual]` is the default for all weapons, and is `owner` when it is not set.

## Targets under the ground and in the air

A projectile with `AU=yes` may hit an object that is under the ground, if its warhead has `AffectsUnderground`. A projectile with `AA=yes` and `AAOnly=yes` takes only targets in the air, and a forced shot at the ground is refused.

`FallingDownTargetingFix=yes` in `[General]` lets a weapon that reaches only the air pick falling objects such as paratroopers. `AIAirTargetingFix=yes` lets a computer player find soldiers and vehicles in the air when it looks over the whole map for a target.
