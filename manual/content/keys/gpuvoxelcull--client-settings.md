---
key: GpuVoxelCull
scope: client-settings
label: GPU voxel culling
when_omitted:
  kind: value
  value: "yes"
---

`GpuVoxelCull=yes`, the default, makes [`GpuVoxels=yes`](/keys/gpuvoxels/) leave out the voxels inside a solid model that the voxels in front of them cover, which leaves the picture unchanged. It lowers the cost of solid models that turn or animate, and a model takes less of the memory the game keeps for voxels. `no` draws every voxel.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It applies while the map is drawn at one target pixel a map pixel, which is every view shown at less than 1.5 screen pixels a map pixel with [`GpuVoxelScale=0`](/keys/gpuvoxelscale/).

A voxel is left out when the seven voxels one step nearer the viewer, along one, two or all three of the model's axes, are all there. The game checks for each part of an object, at the angle it is drawn at, that those seven cover every pixel the voxel would draw. A part drawn at an angle or size at which they do not is drawn from all its voxels, as is a part whose voxels lie more than about a pixel apart.
