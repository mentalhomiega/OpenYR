---
title: Add GpuVoxelBatching and draw GPU voxel objects in shared draw calls
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuVoxelBatching
  effect: added
credit:
- MentalHomiega
---

A map picture with [`GpuVoxels=yes`](/keys/gpuvoxels/) now sends the vehicles and aircraft that follow each other in the picture to the graphics card together, and their shadows in groups that do not overlap, which makes it faster and leaves the picture unchanged. [`GpuVoxelBatching=no`](/keys/gpuvoxelbatching/) sends each one on its own as before.
