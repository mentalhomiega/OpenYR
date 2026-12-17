---
title: Occupy every cell of a large custom foundation
category: bugfix
release: 0.2.0
targets:
- type: key
  id: Foundation
  scope: buildingtype
  effect: changed
credit: [MentalHomiega]
---

A custom foundation of more than 31 cells now occupies all of its cells. Before, only the first 31 were placed on the map, so a large building such as the Mental Omega Epsilon base could be walked through, built over and missed by a team line that targets what stands on a waypoint.
