---
title: Let objects end themselves under conditions (AutoDeath)
category: feature
release: 0.2.0
targets:
- type: system
  id: automatic-death
  effect: added
- type: key
  id: AutoDeath.AfterDelay
  effect: added
- type: key
  id: AutoDeath.AllowLimboed
  effect: added
- type: key
  id: AutoDeath.Behavior
  effect: added
- type: key
  id: AutoDeath.OnAmmoDepletion
  effect: added
- type: key
  id: AutoDeath.OnOwnerChange
  effect: added
- type: key
  id: AutoDeath.OnOwnerChange.ComputerToHuman
  effect: added
- type: key
  id: AutoDeath.OnOwnerChange.HumanToComputer
  effect: added
- type: key
  id: AutoDeath.PlayerMoney.Max
  effect: added
- type: key
  id: AutoDeath.PlayerMoney.Min
  effect: added
- type: key
  id: AutoDeath.PlayerPowerState
  effect: added
- type: key
  id: AutoDeath.TechnosDontExist
  effect: added
- type: key
  id: AutoDeath.TechnosDontExist.AllowLimboed
  effect: added
- type: key
  id: AutoDeath.TechnosDontExist.Any
  effect: added
- type: key
  id: AutoDeath.TechnosDontExist.Houses
  effect: added
- type: key
  id: AutoDeath.TechnosExist
  effect: added
- type: key
  id: AutoDeath.TechnosExist.AllowLimboed
  effect: added
- type: key
  id: AutoDeath.TechnosExist.Any
  effect: added
- type: key
  id: AutoDeath.TechnosExist.Houses
  effect: added
- type: key
  id: AutoDeath.VanishAnimation
  effect: added
credit: [MentalHomiega]
---

An object type's `AutoDeath.*` keys now kill, remove or sell its objects when a time limit runs out, their ammunition is spent, their owner changes, their owner's power or money crosses a limit, or listed object types exist or are gone, as Phobos does. Types without `AutoDeath.Behavior` are not affected.
