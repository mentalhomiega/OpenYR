---
title: Tilted and special vehicle bodies are drawn faster
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A vehicle body, turret or aircraft that the picture cache has no key for was rendered again in every picture. It now keeps the picture of the last pose while the pose stays the same.
