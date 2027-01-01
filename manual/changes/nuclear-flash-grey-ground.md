---
title: Return to the map's own light right after a nuclear flash
category: fix
release: 0.2.0
targets:
- type: key
  id: NukeFlash.Duration
  effect: changed
breaking: false
credit:
- MentalHomiega
---

When a nuclear flash ended at once, as on a map with a large `AmbientChangeStep`, the ground stayed gray and lost the map's tint and detail for up to 15 seconds. The ground was darkened from the picture of the flash, in which bright ground is cut off at white. The ground is now drawn again at each step away from light that bright.
