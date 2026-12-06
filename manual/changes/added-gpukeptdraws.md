---
title: Add GpuKeptDraws and reuse unchanged object drawings between game frames
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuKeptDraws
  effect: added
credit:
- MentalHomiega
---

A map picture drawn with `GpuRender=yes` between two game frames no longer draws again the soldiers, vehicles and animations that have not changed since the picture before, which makes it faster. [`GpuKeptDraws=no`](/keys/gpukeptdraws/) draws every object for every picture as before.
