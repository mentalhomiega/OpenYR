---
title: Keep each building in charge of its light after a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

A load lost the link between a building and the light it casts, such as a lamp post. The ground stayed lit after the building was destroyed, and a loss of power no longer switched the light off. Each building now has its light back after a load.
