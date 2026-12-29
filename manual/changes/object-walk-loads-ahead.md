---
title: Large battles spend less time walking the lists of objects
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The sort of the object layers now asks each object for its place once in place of twice, and both the sort and the pass that draws the objects ask the processor for the next objects ahead of time. The order of the objects and the picture are the same.
