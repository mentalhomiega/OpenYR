---
title: A new map tint is applied once
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

Maps set the red, green and blue of a new tint in three trigger actions in a row, and each of them built every palette of the game again. Only the last of them does so now, and building a palette takes less time. The missions of Foehn Rising do this in the middle of battles, where it stopped the picture for a moment.
