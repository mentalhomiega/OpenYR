---
title: Damaged VQA movies of a mod
category: fix
release: 0.2.0
targets:
- type: format
  id: vqa
  effect: changed
credit: [MentalHomiega]
---

A `.VQA` movie with a chunk larger than its header allows ends at that frame, and one whose header states no frames, no frame rate or no block size does not open. Such a movie could write over the game's memory or end the game.
