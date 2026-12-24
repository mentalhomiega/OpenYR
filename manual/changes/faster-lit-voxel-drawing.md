---
title: Render vehicle pictures faster on the processor
category: performance
release: 0.2.0
targets:
- type: key
  id: GpuVoxels
  effect: changed
breaking: false
credit:
- MentalHomiega
---

When many vehicles turn at once, the game renders a new picture of each hull, turret and barrel. The loop that does this with `GpuVoxels=no` now takes less time for each voxel, so the slowest frames of a large battle are shorter. The pictures are the same.
