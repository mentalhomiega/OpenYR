---
title: The graphics card draws the map in the classic interface
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

With `GpuRender=yes`, the default, the graphics card now draws the map view in the classic interface as it does in the modern one. Before, the processor drew it there, which was several times slower on a large mission at a wide view. The **Classic** graphics preset still turns GPU rendering off.
