---
title: Keep the frame counts of animation types across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

An animation type whose frame counts were 0 in the running game took them from its picture after a load, so the animation could last longer than before the save. The frame on which an animation leaves a scorch mark was measured again as well. A load now keeps the values of the running game.
