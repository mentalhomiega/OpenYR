---
title: Add GpuVoxelVisibleSets and draw still GPU voxel objects from the voxels that show
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuVoxelVisibleSets
  effect: added
credit:
- MentalHomiega
---

[`GpuVoxels=yes`](/keys/gpuvoxels/) now draws an object that keeps its angle from only the voxels that show at that angle, with the same picture. [`GpuVoxelVisibleSets=no`](/keys/gpuvoxelvisiblesets/) turns that off.
