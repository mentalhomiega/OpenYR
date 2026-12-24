---
title: Keep rocks off random map start points
category: fix
release: 0.2.0
targets:
- type: system
  id: map-generation
  effect: changed
credit: [MentalHomiega]
---

Random maps no longer scatter rocks on the ground around a start point, where one could leave a construction yard no room to deploy. The same seed gives the same map as before apart from those rocks. [Random map generation](/systems/map-generation/#start-points-and-the-layout-spread) gives the rule.
