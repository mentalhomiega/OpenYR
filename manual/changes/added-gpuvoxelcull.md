---
title: Add GpuVoxelCull for leaving out hidden voxels of GPU voxel objects
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuVoxelCull
  effect: added
credit:
- MentalHomiega
---

[`GpuVoxelCull=yes`](/keys/gpuvoxelcull/) makes [`GpuVoxels=yes`](/keys/gpuvoxels/) leave out the voxels that their neighbours hide, which is faster for solid models and can leave specks in a vehicle's picture. The default `no` changes nothing.
