---
title: Keep a very large selection on the GPU
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A map view with more than about 14,000 sprites in it, which the health bars of some 900 selected units reach, no longer drops to software drawing. With 1,521 units selected at the furthest zoom at 3840x2160, a picture took 41 ms and the game ran at half speed; it now takes 9 ms and the game keeps its pace.
