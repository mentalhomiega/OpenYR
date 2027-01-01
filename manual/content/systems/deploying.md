---
title: Deploying
summary: "Phobos keys for vehicles that deploy, for what their ammunition has to do with it, and for soldiers of computer players."
category: units-movement
keys:
  - Ammo.AutoDeployMinimumAmount
  - Ammo.AutoDeployMaximumAmount
  - Ammo.DeployUnlockMinimumAmount
  - Ammo.DeployUnlockMaximumAmount
  - Ammo.AddOnDeploy
  - IsSimpleDeployer.ConsiderPathfinding
  - IsSimpleDeployer.DisallowedLandTypes
  - DeployDir
  - DeployingAnims
  - DeployingAnim.KeepUnitVisible
  - DeployingAnim.ReverseForUndeploy
  - DeployingAnim.UseUnitDrawer
  - Deploy.SkipPassengerUnload
  - Deploy.NoPassenger
  - Deploy.NoTiberium
  - InfantryAutoDeploy
related:
  - type: system
    id: weapon-choice
---

These keys go in the section of a unit. They follow the Phobos documentation.

## Ammunition

| Key | Default | Effect |
|---|---|---|
| `Ammo.AutoDeployMinimumAmount` | none | The vehicle deploys by itself when it has at least this many shots. |
| `Ammo.AutoDeployMaximumAmount` | none | The vehicle deploys by itself when it has at most this many shots. A simple deployer packs up and deploys again while it has them, so `Ammo.AddOnDeploy` has to take it out of the range. |
| `Ammo.DeployUnlockMinimumAmount` | none | The vehicle can only deploy with at least this many shots. |
| `Ammo.DeployUnlockMaximumAmount` | none | The vehicle can only deploy with at most this many shots. |
| `Ammo.AddOnDeploy` | `0` | The shots it gains, or with a negative number loses, when it deploys. |

The limits for an unlock also hold for a vehicle that packs up again.

## Simple deployers

These keys belong to vehicles with `IsSimpleDeployer=yes`.

| Key | Default | Effect |
|---|---|---|
| `IsSimpleDeployer.ConsiderPathfinding` | `no` | The vehicle only deploys on a cell where it could drive, or where the type it becomes could. |
| `IsSimpleDeployer.DisallowedLandTypes` | none | The kinds of land on which it cannot deploy, such as `road,clear`. |
| `DeployDir` | the game's | The facing it turns to first, from 0 for north to 7 for northwest. With `-1` it deploys as it stands. |
| `DeployingAnims` | `DeployingAnim` | The animation as it deploys. With eight entries, each facing has its own. |
| `DeployingAnim.KeepUnitVisible` | `no` | The vehicle stays visible under that animation. |
| `DeployingAnim.ReverseForUndeploy` | `yes` | The animation plays backwards as the vehicle packs up. |
| `DeployingAnim.UseUnitDrawer` | `yes` | The animation has the colors of the vehicle. |

A hover vehicle that settles on the ground with `DeployToLand=yes` is not supported.

## Passengers and cargo

| Key | Default | Effect |
|---|---|---|
| `Deploy.SkipPassengerUnload` | `no` | A deploy order never unloads the passengers. |
| `Deploy.NoPassenger` | `no` | The vehicle can only deploy while it is empty. |
| `Deploy.NoTiberium` | `no` | The vehicle can only deploy while it carries no ore. |

## Soldiers

With `InfantryAutoDeploy=yes`, a soldier of a computer player that has a target deploys when its deployed weapon reaches it. `[General]` has the default.
