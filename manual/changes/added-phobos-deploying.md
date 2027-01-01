---
title: Add the Phobos keys for deploying
category: feature
release: 0.2.0
targets:
- type: system
  id: deploying
  effect: added
- type: key
  id: Ammo.AutoDeployMinimumAmount
  effect: added
- type: key
  id: Ammo.AutoDeployMaximumAmount
  effect: added
- type: key
  id: Ammo.DeployUnlockMinimumAmount
  effect: added
- type: key
  id: Ammo.DeployUnlockMaximumAmount
  effect: added
- type: key
  id: Ammo.AddOnDeploy
  effect: added
- type: key
  id: IsSimpleDeployer.ConsiderPathfinding
  effect: added
- type: key
  id: IsSimpleDeployer.DisallowedLandTypes
  effect: added
- type: key
  id: DeployDir
  scope: technotype
  effect: added
- type: key
  id: DeployingAnims
  effect: added
- type: key
  id: DeployingAnim.KeepUnitVisible
  effect: added
- type: key
  id: DeployingAnim.ReverseForUndeploy
  effect: added
- type: key
  id: DeployingAnim.UseUnitDrawer
  effect: added
- type: key
  id: Deploy.SkipPassengerUnload
  effect: added
- type: key
  id: Deploy.NoPassenger
  effect: added
- type: key
  id: Deploy.NoTiberium
  effect: added
- type: key
  id: InfantryAutoDeploy
  scope: global-rules
  effect: added
- type: key
  id: InfantryAutoDeploy
  scope: technotype
  effect: added
credit: [MentalHomiega]
---

Deploying can depend on the ammunition, the kind of land, the passengers and the cargo of a vehicle, and can have a facing and an animation of its own. [Deploying](/systems/deploying/) lists the keys.
