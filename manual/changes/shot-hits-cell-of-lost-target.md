---
title: "Send a shot on to the ground where its target stood"
category: fix
release: 0.2.0
targets:
- type: system
  id: projectile-flight
  effect: changed
- type: key
  id: MissileSafetyAltitude
  effect: changed
- type: key
  id: RetargetAccuracy
  effect: changed
credit:
- MentalHomiega
---

A projectile whose target on the ground is destroyed, captured, boards something or starts to cloak now flies on to the cell the target stood on, as in Yuri's Revenge. Before, it turned away, climbed and went off `MissileSafetyAltitude` above the ground without doing anything. Only a projectile whose target was in the air still does that.
