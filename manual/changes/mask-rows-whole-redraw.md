---
title: Zoom changes redraw the map faster
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A redraw of the whole map, as a zoom step causes, spent a fifth of its time writing empty highlight rows with `GpuRender=yes`. Those rows are now skipped.
