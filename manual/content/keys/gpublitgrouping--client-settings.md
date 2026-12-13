---
key: GpuBlitGrouping
scope: client-settings
label: GPU blit grouping
when_omitted:
  kind: value
  value: "yes"
---

`GpuBlitGrouping=yes`, the default, makes a map picture that the graphics card draws (`GpuRender=yes`) draw its shapes and shadows each in runs, and with [`GpuVoxels=yes`](/keys/gpuvoxels/) also the voxel shadows and the voxel objects, where that leaves the picture unchanged. That is faster than switching between them for every object. `no` draws everything in the order the game recorded it.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. A drawing keeps its place behind every earlier drawing whose rectangle it touches, and nothing moves across a sonic wave or a cloak ripple, which show the picture under them.
