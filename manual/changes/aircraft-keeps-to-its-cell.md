---
title: Keep an aircraft on course once it is over its landing cell
category: fix
release: 0.2.0
targets:
- type: system
  id: aircraft-operations
  effect: changed
credit: [MentalHomiega]
---

An aircraft on a move order now finishes its approach once it is over the cell it was sent to, as in the original game. Before, it could still pick another cell beside it and circle back. In mods made for Ares, a spawned aircraft that returns to a flying owner also no longer takes that owner for an obstacle, so the drones of Mental Omega's Quetzal dock on their first approach.
