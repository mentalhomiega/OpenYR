---
title: Show a sensor array's ring at the range it senses
category: fix
release: 0.2.0
targets:
- type: key
  id: SensorsSight
  effect: changed
- type: key
  id: CloakRadiusInCells
  effect: changed
credit: [MentalHomiega]
---

The ring of a selected `SensorArray=yes` structure with `HasRadialIndicator=yes` now has the radius of its `SensorsSight`, as in Ares. It used `CloakRadiusInCells`, so Mental Omega's Sensor Tower showed a ring of 20 cells while it senses 9.
