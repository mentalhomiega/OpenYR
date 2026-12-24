---
key: GpuTerrain
scope: client-settings
label: GPU terrain
when_omitted:
  kind: value
  value: "no"
---

`GpuTerrain=yes` makes the graphics card keep its own copy of the map view's ground picture and its depths: the ground, smudges, overlays, terrain objects, tile shadows and still buildings, drawn from the same pictures the game draws in software. The map view then shows that copy, and hides objects behind buildings, trees and cliffs by its depths. The picture on screen is the same as with `no`, the default. The game still draws its own ground picture as well, and shows that one whenever the graphics card has no whole copy.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It takes effect only while [`GpuRender=yes`](/keys/gpurender/) draws the map view, in the modern interface on Direct3D 11. It is a development key for moving the ground drawing to the graphics card. It saves the uploads of the ground picture, which makes a redraw of the whole view at 3840x2160 about a fifth shorter, and costs graphics memory.
