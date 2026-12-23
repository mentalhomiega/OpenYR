---
title: Leave a vehicle where it is set down
category: fix
release: 0.2.0
targets:
- type: key
  id: NoQueueUpToEnter
  effect: changed
- type: key
  id: Abductor
  effect: changed
credit: [MentalHomiega]
---

A vehicle that is taken off the map while it drives, by a transport it boards on the move, an abductor weapon or a structure that trigger action 125 places on it, now stays where it is set down. Before, it jumped back to the cell it was entering when it left the map.
