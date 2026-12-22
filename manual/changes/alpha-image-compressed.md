---
title: Refuse a compressed shape as an AlphaImage
category: fix
release: 0.2.0
targets:
- type: key
  id: AlphaImage
  effect: changed
credit: [MentalHomiega]
---

An `AlphaImage=` that named an ordinary, compressed shape drew noise over the ground and could crash the game, since the light is read as plain pixels. Such a shape now gives no light, and the debug log names it.
