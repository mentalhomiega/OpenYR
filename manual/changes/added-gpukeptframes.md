---
title: Add GpuKeptFrames and stop comparing shape frames in every GPU map picture
category: feature
release: 0.2.0
targets:
- type: key
  id: GpuKeptFrames
  effect: added
credit:
- MentalHomiega
---

A map picture drawn with `GpuRender=yes` no longer compares each shape frame in view with the copy the graphics card holds, and keeps uncompressed frames on the graphics card as well, which makes it faster. [`GpuKeptFrames=no`](/keys/gpukeptframes/) compares and copies as before.
