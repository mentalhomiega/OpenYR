---
key: GpuVoxelVisibleSets
scope: client-settings
label: GPU voxel visible sets
when_omitted:
  kind: value
  value: "yes"
---

`GpuVoxelVisibleSets=yes`, the default, makes [`GpuVoxels=yes`](/keys/gpuvoxels/) draw a voxel object that keeps its angle from only the voxels that show at that angle, which is faster and leaves the picture unchanged. `no` draws every voxel of every object in every picture.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It applies while the map is drawn at one target pixel a map pixel, which is every view shown at less than 1.5 screen pixels a map pixel with [`GpuVoxelScale=0`](/keys/gpuvoxelscale/). The game works out the voxels that show for a part of an object once that part has been drawn at the same angle in three pictures, and it works out at most about 100,000 voxels' worth in one picture, so a scene with many objects reaches full speed over its first pictures. An object that turns a little in every picture, as one does with [`GpuVoxelSmooth=yes`](/keys/gpuvoxelsmooth/) while it turns, is drawn from all its voxels until it stops.
