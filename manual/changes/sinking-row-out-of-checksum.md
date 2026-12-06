---
title: Keep a sinking ship's draw-only waterline row out of the sync checksum
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A sinking ship or vehicle keeps the screen row below which it is cut off, so that it slides beneath the surface. Only a machine that draws the sinking object works that row out, and it depends on where that player's view is. The row was part of the object's checksum, so two players in one match got different checksums for the same ship if only one of them had it on screen. The checksum no longer includes the row, as in the original game, and nothing about how the ship looks has changed.
