---
title: Send new Chrono Legionnaires to the rally point
category: fix
release: 0.2.0
targets:
- type: system
  id: production
  effect: changed
- type: key
  id: Teleporter
  effect: changed
credit:
- MentalHomiega
---

A soldier with `Teleporter=yes`, such as the Chrono Legionnaire, now warps from the barracks to the rally point, as in Yuri's Revenge. Before, an order to the cell in front of the barracks replaced the rally point, and the soldier stayed there.
