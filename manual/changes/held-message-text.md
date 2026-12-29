---
title: On-screen messages no longer slow the game while they stand
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A message at the top left was printed again in every frame, and the rows it is on were cleared, copied and compared again each time. With the map drawn by the GPU, messages now stay in place until one comes, goes or changes. This applies to messages at the size 100, which is what a 4K screen gets by default.
