---
key: GpuTerrain
scope: client-settings
label: GPU terrain
when_omitted:
  kind: value
  value: "no"
---

`GpuTerrain=yes` makes the graphics card keep its own copy of the map view's ground picture and its depths: the ground, smudges, overlays, terrain objects, tile shadows and still buildings, drawn from the same pictures the game draws in software. The picture on screen is the same as with `no`, the default: the game still draws and shows its own ground picture, and the copy is only compared with it by the `layercheck` test step.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It takes effect only while [`GpuRender=yes`](/keys/gpurender/) draws the map view, in the modern interface on Direct3D 11. It is a development key for moving the ground drawing to the graphics card and does not make the game faster.
