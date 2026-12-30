---
title: "Let a vehicle that converts to a type with unlimited ammunition go on firing"
category: fix
release: 0.2.0
targets:
- type: key
  id: Convert.Water
  scope: unittype
  effect: changed
- type: key
  id: Convert.Land
  scope: unittype
  effect: changed
credit:
- MentalHomiega
---

A vehicle that turns into a type without `Ammo` now has unlimited ammunition, whatever the old type had left. Before, it kept the rounds of the old type and never got new ones. In Mental Omega a Robot Tank that had been in the water stopped firing for good soon after it was back on land.
