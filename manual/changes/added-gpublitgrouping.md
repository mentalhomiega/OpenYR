---
title: Add GpuBlitGrouping and draw GPU map pictures with voxels in runs
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuBlitGrouping
  effect: added
credit:
- MentalHomiega
---

A map picture with [`GpuVoxels=yes`](/keys/gpuvoxels/) now draws its shapes, voxel shadows and voxel objects in runs where the picture stays the same, which makes it faster. [`GpuBlitGrouping=no`](/keys/gpublitgrouping/) draws in the recorded order as before.
