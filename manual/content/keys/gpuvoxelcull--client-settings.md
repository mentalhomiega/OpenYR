---
key: GpuVoxelCull
scope: client-settings
label: GPU voxel culling
when_omitted:
  kind: value
  value: "no"
---

`GpuVoxelCull=yes` makes [`GpuVoxels=yes`](/keys/gpuvoxels/) leave out every voxel that has a neighbour on each of its three sides turned toward the viewer. It lowers the cost of solid models, most of all of large ones that turn or animate in every picture. The picture can change: where the voxels of a model's surface leave a pixel uncovered, the voxel behind them no longer fills it, so a vehicle can show dark or see-through specks. `no`, the default, draws them.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It has no effect with `GpuVoxelLayerDepth=Ordered`.
