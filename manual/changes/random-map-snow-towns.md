---
title: Random snow maps with towns no longer freeze the game
category: fix
release: 0.2.0
targets:
- type: key
  id: RandomMap
  effect: changed
credit:
- MentalHomiega
---

A random map whose towns use building types the rules do not define now leaves those buildings out. Before, the generator searched for them without end, and the game froze on a snow map with Cities above 0.
