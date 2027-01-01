---
title: Let structures follow waypoint orders
category: feature
release: 0.2.0
targets:
- type: key
  id: BuildingWaypoints
  effect: added
- type: system
  id: waypoint-paths
  effect: changed
credit: [MentalHomiega]
---

With the Phobos key `BuildingWaypoints`, armed structures take attack orders in planning mode and carry them out in turn. A structure takes no order to move and has no loops.
