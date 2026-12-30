---
title: Ground tiles are drawn faster
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The loop that draws a ground tile in software no longer keeps its place in shared memory, so the compiler can hold it in registers. It matters in the frames that draw the whole view again, such as a change of the map's light or a revealed map.
