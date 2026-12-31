---
title: Give a garrison the firing range of its structure
category: fix
release: 0.2.0
targets:
- type: key
  id: OccupyWeaponRange
  effect: changed
- type: system
  id: garrisons
  effect: changed
credit:
- MentalHomiega
---

A garrison now fires `OccupyWeaponRange` cells far plus half the shorter side of its structure, as in Yuri's Revenge. Before, `OccupyWeaponRange` only set how far the garrison looked for targets, and the occupants' weapons kept their own `Range`. With the original rules, a garrison in a structure one cell wide now reaches 5 cells instead of 6, and one in a structure of 4x4 cells reaches 7.
