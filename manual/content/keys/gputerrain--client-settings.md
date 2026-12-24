---
key: GpuTerrain
scope: client-settings
label: GPU terrain
when_omitted:
  kind: value
  value: "no"
---

`GpuTerrain=yes` makes the graphics card keep its own copy of the map view's ground picture and its depths: the ground, smudges, overlays, terrain objects, tile shadows and still buildings, drawn from the same pictures the game draws in software. The map view then shows that copy, and hides objects behind buildings, trees and cliffs by its depths. The picture on screen is the same as with `no`, the default. While the graphics card draws every picture of the map view, the game leaves its own ground picture undrawn, and draws it whole again when something needs it.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It takes effect only while [`GpuRender=yes`](/keys/gpurender/) draws the map view, in the modern interface on Direct3D 11. It is a development key for moving the ground drawing to the graphics card. It makes a redraw of the whole view at 3840x2160 more than twice as fast, and costs graphics memory. With [`GpuVoxels=yes`](/keys/gpuvoxels/) and Enhanced highlights the game draws its own ground picture always, and gains less.
