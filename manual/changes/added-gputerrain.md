---
title: Add GpuTerrain for a tile layer kept by the graphics card
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuTerrain
  effect: added
credit:
- MentalHomiega
---

[`GpuTerrain=yes`](/keys/gputerrain/) makes the graphics card keep its own copy of the map view's ground and draw the map view from it. The default `no` changes nothing.
