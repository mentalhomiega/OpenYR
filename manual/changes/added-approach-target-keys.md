---
title: Approach target keys (ApproachTarget.StopWhenInRange, ApproachTarget.PursuitTarget)
category: feature
release: 0.2.0
targets:
- type: key
  id: ApproachTarget.StopWhenInRange
  effect: added
- type: key
  id: ApproachTarget.PursuitTarget
  effect: added
- type: key
  id: AttackMove.StopWhenTargetAcquired
  effect: added
- type: key
  id: AttackMove.PursuitTarget
  effect: added
credit: [MentalHomiega]
---

A type can now stop as soon as its target is in range, or approach the target itself, as with Phobos. `AttackMove.StopWhenTargetAcquired` and `AttackMove.PursuitTarget` are read as the older names of the two keys.
