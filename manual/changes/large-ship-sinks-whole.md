---
title: Draw a large sinking ship whole
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A large vehicle or ship with a turret is no longer cut off where it reaches more than 80 pixels from its center, as the raised bow of a sinking cruiser did. The limit is 128 pixels, as in Yuri's Revenge.

A sinking ship disappears below the bottom of the picture it had when it started to sink, as in Yuri's Revenge. Before, the line lay too high for some ships and too low for others: 18 pixels too high for a Mental Omega cruiser, 45 pixels too low for a destroyer.
