---
title: Add RetargetSelf for split projectiles
category: feature
release: 0.2.0
targets:
- type: key
  id: RetargetSelf
  effect: added
- type: key
  id: RetargetSelf.Probability
  effect: added
- type: key
  id: RetargetAccuracy
  effect: changed
credit: [MentalHomiega]
---

A `Splits=yes` projectile now reads `RetargetSelf`, which keeps its bomblets off the carrier's firer, and `RetargetSelf.Probability`, the chance that a bomblet which draws the firer keeps it. The defaults give the old behaviour.
