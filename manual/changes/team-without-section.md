---
title: Load a map that names a team it does not define
category: fix
release: 0.2.0
targets:
- type: key
  id: TaskForce
  effect: changed
credit: [MentalHomiega]
---

An `[AITriggerTypes]` line that named a team listed without a section of its own crashed the game while the map loaded, and a reinforcement action for a team the map does not define crashed it when the trigger fired. Such a team now has no members, so nothing is built or brought in for it, and the debug log names it.
