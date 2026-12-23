---
title: Drop a moving vehicle where the Magnetron lets it go
category: fix
release: 0.2.0
targets:
- type: key
  id: IsLocomotor
  effect: changed
credit: [MentalHomiega]
---

A vehicle that is driving when a Magnetron lifts it now stays on the cell where it is dropped. Before, it jumped back to the place where it was lifted, and the cell it had been entering stayed taken while it hung in the air.
