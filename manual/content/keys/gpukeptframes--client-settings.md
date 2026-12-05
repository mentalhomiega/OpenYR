---
key: GpuKeptFrames
scope: client-settings
label: GPU kept frames
when_omitted:
  kind: value
  value: "yes"
---

`GpuKeptFrames=yes`, the default, makes a map picture drawn with `GpuRender=yes` take each shape frame from the copy the graphics card already holds without comparing that copy with the file's data, and keep uncompressed frames there too. `no` compares every compressed frame in view once per picture and sends every uncompressed frame again each time it is drawn. The picture is the same either way; `yes` is faster.

The key is read from the `[Video]` section of `RA2MD.INI`; the settings pages have no row for it. It covers frames of shape files that an archive holds in memory. A shape file loaded on its own is compared and sent as with `no`.
