---
title: "Convert across a shore to another locomotor safely"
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

A vehicle whose `Convert.Water` or `Convert.Land` names a type with another `Locomotor` now changes locomotor once the old one has finished its step, and drives on to its destination. Before, it stopped at the shore, and the game could crash.
