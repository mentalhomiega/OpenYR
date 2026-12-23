---
title: Send a harvester back to work when its refinery is sold or captured
category: fix
release: 0.2.0
targets:
- type: system
  id: tiberium
  effect: changed
- type: system
  id: veins
  effect: changed
credit: [MentalHomiega]
---

A player's harvester or weeder on its way to a refinery that is sold or captured now always goes back to harvesting. Before, it stood on guard when it reached the next cell, or stood still, just after the sale.
