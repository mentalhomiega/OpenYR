---
title: Put the number rounding mode back before each frame
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit:
- MentalHomiega
---

The game sets the processor's rounding mode again before each game frame. A graphics driver or an overlay that changes the mode on one machine no longer puts a network match out of sync. The debug log still notes the change.
