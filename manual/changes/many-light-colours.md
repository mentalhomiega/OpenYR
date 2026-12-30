---
title: Ground lit in many colours stays on the graphics card
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

With `GpuTerrain=yes` a view with hundreds of light colours, as in some missions of Foehn Rising, was drawn without the graphics card, because its colour tables did not fit. They fit now, and the debug log names any data that does not.
