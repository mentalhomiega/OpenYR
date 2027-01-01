---
title: Set the repairs of each structure
category: feature
release: 0.2.0
targets:
- type: key
  id: Units.RepairRate
  effect: added
- type: key
  id: Units.RepairStep
  effect: added
- type: key
  id: Units.RepairPercent
  effect: added
- type: key
  id: Units.UseRepairCost
  effect: added
- type: key
  id: EngineerRepairAmount
  effect: added
- type: key
  id: BuildingRepairedSound
  scope: buildingtype
  effect: added
credit: [MentalHomiega]
---

A service depot, hospital or reloading pad in `rulesmd.ini` can set the speed and the price of its repairs. `EngineerRepairAmount` limits the health an engineer restores.
