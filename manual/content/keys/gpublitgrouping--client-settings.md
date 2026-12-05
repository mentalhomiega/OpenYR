---
key: GpuBlitGrouping
scope: client-settings
label: GPU blit grouping
when_omitted:
  kind: value
  value: "yes"
---

`GpuBlitGrouping=yes`, the default, makes a map picture with [`GpuVoxels=yes`](/keys/gpuvoxels/) draw the shapes, the voxel shadows and the voxel objects each in runs, where that leaves the picture unchanged, which is faster than switching between them for every object. `no` draws everything in the order the game recorded it.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. A drawing keeps its place behind every earlier drawing whose rectangle it touches, and nothing moves across a sonic wave or a cloak ripple, which show the picture under them. A picture without voxel objects on the GPU is drawn in the recorded order whatever the key says.
