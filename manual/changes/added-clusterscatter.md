---
title: Set how far cluster blasts scatter (ClusterScatter.Min, ClusterScatter.Max)
category: feature
release: 0.2.0
targets:
- type: key
  id: ClusterScatter.Min
  effect: added
- type: key
  id: ClusterScatter.Max
  effect: added
credit: [MentalHomiega]
---

A `Cluster` projectile's later blasts can now land between `ClusterScatter.Min` and `ClusterScatter.Max` cells from the first, as in Phobos. Projectiles without the keys scatter one to two cells as before.
