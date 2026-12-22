---
title: Stop triggers that force each other without end
category: fix
release: 0.2.0
targets:
- type: action
  id: TACTION_FORCE_TRIGGER
  effect: changed
credit: [MentalHomiega]
---

A map with a trigger that forced itself, or with two that forced each other, crashed the game when the first of them fired. Forcing now stops fifty levels deep, and the debug log names the trigger.
