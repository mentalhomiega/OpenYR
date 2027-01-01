---
title: Chronoshift screen effect without drawing
category: fix
release: 0.2.0
targets:
- type: action
  id: TACTION_CHRONO_SCREEN_EFFECT
  effect: changed
credit: [MentalHomiega]
---

The chronoshift screen effect of a trigger locks the player's input while it runs. The input now comes back when the effect's time is up. Before, it came back only when the next picture was drawn, so a game that ran without drawing kept it locked.
