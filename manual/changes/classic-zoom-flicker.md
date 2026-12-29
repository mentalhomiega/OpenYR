---
title: Stop the classic interface's map flickering while zooming
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

In the classic interface, the first picture after a zoom that changes how much of the map is drawn now shows the map at the new zoom. Before, each step out and the end of each zoom in showed the previous picture once more at the wrong scale, and the first zoom away from 1 showed a black map, which looked like flicker. The modern interface had the same fault when `GpuRender` was off.
