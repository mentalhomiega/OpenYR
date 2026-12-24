---
title: Keep the next order of a unit whose destination cannot be reached
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

A unit compares the movement zone it stands in with the zone of its destination, as in the original, and searches for no route when they differ. Before, it compared the zone at the end of its journey with the destination, which is the same place, so it searched for a route, failed, and replaced its next order with a guard order. In the Mental Omega mission Red Dawn Rising an empty Soviet transport sent to hunt therefore stopped at the map edge, where the player's ground forces could not destroy it. It now drives at the player's base.
