---
title: Check that drawing the map leaves the game state unchanged
category: feature
release: 0.2.0
targets:
- type: command
  id: launch:draw-pure-check
  effect: added
credit:
- MentalHomiega
---

`-DRAWPURECHECK=<interval>` compares the saved game state and each object's sync checksum before and after every map draw, or every second draw with `2`, and logs each value a draw changed. Each checked draw saves the state twice, so the game plays much slower while the check is on.
