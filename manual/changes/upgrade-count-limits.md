---
title: Limit a structure's upgrades to the three it can hold
category: fix
release: 0.2.0
targets:
- type: key
  id: Upgrades
  effect: changed
credit: [MentalHomiega]
---

A `[Structures]` row with an upgrade count of four or more, or a rule such as `Upgrades=1000000`, crashed the game while the map loaded, and `Upgrades=4` let a fourth plug overwrite other data of the structure. The count now stops at three, and the debug log names the row or the type.
