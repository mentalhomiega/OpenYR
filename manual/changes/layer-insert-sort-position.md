---
title: Read the sort position once when an object joins a draw layer
category: performance
release: 0.2.0
targets:
- type: system
  id: building-animations
  effect: changed
breaking: false
credit:
- MentalHomiega
---

An object that joins a draw layer is put in front of the first object that sorts after it. The search used to work out the new object's sort position again for every object it passed, and each sort position read the object's draw coordinate twice. Both are now read once. The order of the layer is the same. Missions that start many animations each frame gain most: on the Mental Omega mission ARELE, where a unit's attached effect starts a new animation every frame, the game logic takes about 8% less time.
