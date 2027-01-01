---
title: End the animation of a draining disc safely
category: fix
release: 0.2.0
targets:
- type: key
  id: DrainAnimationType
  effect: changed
credit: [MentalHomiega]
---

The disc kept a reference to its `DrainAnimationType` animation after the animation had gone, which could end the game.
