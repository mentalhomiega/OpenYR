---
title: Load a map whose vehicles follow each other in a circle
category: fix
release: 0.2.0
targets:
- type: format
  id: scenario-objects
  effect: changed
credit: [MentalHomiega]
---

A `[Units]` row whose follower led back to it froze the game when one of the vehicles moved, or crashed it when one changed sides. The link that closes the circle is now left out, and the debug log names its row.
