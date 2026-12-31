---
title: Orders to a unit in the door of the war factory follow Yuri's Revenge
category: fix
release: 0.2.0
targets:
- type: system
  id: production
  effect: changed
credit: [MentalHomiega]
---

A unit that is about to leave the war factory keeps other orders for later, except an order to the door cell itself. That cell was read one cell too far inside, so an order to the door cell was kept back too, and the unit drove out and then returned to the door.
