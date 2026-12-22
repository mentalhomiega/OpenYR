---
title: "Count failed placements of a structure the computer lost"
category: fix
release: 0.2.0
targets:
- type: key
  id: AIPlacementSearchFailures
  effect: changed
- type: system
  id: ai-base-building
  effect: changed
credit:
- MentalHomiega
---

A computer player that cannot put a lost structure back on its old cell, and finds no other place for it, now drops it from its plan after `AIPlacementSearchFailures` tries, as for any other structure. Before, it built and refunded the structure without end and built nothing else.
