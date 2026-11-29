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

[`GpuVoxelCull`](/keys/gpuvoxelcull/) makes [`GpuVoxels=yes`](/keys/gpuvoxels/) leave out the voxels inside a solid model that the voxels in front of them cover. The picture is unchanged, and `yes` is the default. `GpuVoxelCull=no` draws every voxel.
