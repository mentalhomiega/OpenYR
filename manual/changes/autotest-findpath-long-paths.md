---
title: Run the findpath test step on long paths without crashing
category: internal
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The test script steps `findpath` and `enemyfindpath` kept room for a path of 256 steps, and a longer path crashed the game. They now hold the longest path the search returns.
