---
title: Cloaking enemy vehicles stay on the GPU
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

With `GpuRender=yes` and `GpuVoxels=no`, the map view was drawn in software for as long as an enemy vehicle in view was in the last quarter of cloaking or decloaking, which several Mental Omega missions show for hundreds of frames. The GPU now draws those frames, with the same picture.
