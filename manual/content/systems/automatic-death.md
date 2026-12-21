---
title: Automatic death
summary: "Conditions under which an object kills, removes or sells itself: a time limit, running out of ammunition, a change of owner, its owner's power and money, and whether other object types exist."
category: units-movement
keys:
  - AutoDeath.AfterDelay
  - AutoDeath.AllowLimboed
  - AutoDeath.Behavior
  - AutoDeath.OnAmmoDepletion
  - AutoDeath.OnOwnerChange
  - AutoDeath.OnOwnerChange.ComputerToHuman
  - AutoDeath.OnOwnerChange.HumanToComputer
  - AutoDeath.PlayerMoney.Max
  - AutoDeath.PlayerMoney.Min
  - AutoDeath.PlayerPowerState
  - AutoDeath.TechnosDontExist
  - AutoDeath.TechnosDontExist.AllowLimboed
  - AutoDeath.TechnosDontExist.Any
  - AutoDeath.TechnosDontExist.Houses
  - AutoDeath.TechnosExist
  - AutoDeath.TechnosExist.AllowLimboed
  - AutoDeath.TechnosExist.Any
  - AutoDeath.TechnosExist.Houses
  - AutoDeath.VanishAnimation
related:
  - type: system
    id: transports
---

An object whose type sets [`AutoDeath.Behavior`](/keys/autodeath.behavior/) is checked once every game frame. When a condition is met it ends as that key says. The keys follow the Phobos documentation's "Kill Object Automatically" section. Types without `AutoDeath.Behavior` are not affected.

## Order of the checks

The check runs early in the object's frame; EMP, the Iron Curtain and cloaking do not stop it. The first condition that holds ends the object:

1. An owner change marked it, under [`AutoDeath.OnOwnerChange`](/keys/autodeath.onownerchange/).
2. Its ammunition is spent, under [`AutoDeath.OnAmmoDepletion`](/keys/autodeath.onammodepletion/).
3. Its [`AutoDeath.AfterDelay`](/keys/autodeath.afterdelay/) has run out. The count starts on the object's first check.
4. Its owner's power, under [`AutoDeath.PlayerPowerState`](/keys/autodeath.playerpowerstate/).
5. Its owner's money, under [`AutoDeath.PlayerMoney.Max`](/keys/autodeath.playermoney.max/) and [`AutoDeath.PlayerMoney.Min`](/keys/autodeath.playermoney.min/).
6. [`AutoDeath.TechnosDontExist`](/keys/autodeath.technosdontexist/), then [`AutoDeath.TechnosExist`](/keys/autodeath.technosexist/).

No condition draws a random number, so every copy of a network game reaches the same result. Phobos checks conditions 4 to 6 once a frame for all objects of one type and owner; here each object checks them itself, so an object that was checked before a condition changed within a frame dies one frame later than in Phobos.

## Passengers

A passenger gets no frame of its own, so the passengers of every transport are checked before the objects' frames start, once a frame. Only a passenger that has been on the map before is checked: an object created inside a transport, such as a starting cargo, is not checked until it first leaves. Soldiers in a garrisoned structure and objects that are off the map for other reasons are not checked. [`AutoDeath.AllowLimboed=no`](/keys/autodeath.allowlimboed/) turns the check off for passengers of a type.

A passenger that meets a condition is taken out of its transport and removed, whatever `AutoDeath.Behavior` says, with no animation and no death. Its own passengers die with it, and it counts as a loss of its owner. When it was the gunner of a vehicle whose weapon follows its first passenger, the next passenger takes the gunner's place.
