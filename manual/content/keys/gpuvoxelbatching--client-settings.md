---
key: GpuVoxelBatching
scope: client-settings
label: GPU voxel batching
when_omitted:
  kind: value
  value: "yes"
---

`GpuVoxelBatching=yes`, the default, makes a map picture with [`GpuVoxels=yes`](/keys/gpuvoxels/) send the vehicles and aircraft that follow each other in the picture to the graphics card in shared draw calls, up to 64 model layers in one, and their shadows in groups in which no shadow overlaps another. `no` sends each vehicle, aircraft and shadow on its own. The picture is the same either way; `yes` is faster.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. A cloaked or half-transparent object is always sent on its own, and so is everything with `GpuVoxels=no`.
