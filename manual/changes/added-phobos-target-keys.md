---
title: Add the last Phobos keys for targets
category: feature
release: 0.2.0
targets:
- type: key
  id: AU
  effect: added
- type: key
  id: AAOnly
  effect: added
- type: key
  id: FallingDownTargetingFix
  effect: added
- type: key
  id: AIAirTargetingFix
  effect: added
- type: system
  id: weapon-targets
  effect: changed
credit: [MentalHomiega]
---

`AU` lets a projectile reach objects under the ground, and `AAOnly` keeps an anti-air projectile from any target that is not in the air. `FallingDownTargetingFix` lets anti-air weapons pick paratroopers as they fall. `AIAirTargetingFix` lets a computer player find soldiers and vehicles in the air when it looks over the whole map.
