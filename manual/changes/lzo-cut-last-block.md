---
title: Load a terrain pack whose last LZO block is cut short, as gamemd does
category: fix
release: 0.2.0
targets:
- type: format
  id: scenario-terrain
  effect: changed
credit:
- MentalHomiega
---

A scenario whose `[IsoMapPack4]` or `[IsoMapPack5]` section ends partway through a block now loads with the cells read before that block, as gamemd loads it, when those cells end on a whole record. Before, such a map was refused as damaged; the Mental Omega Gedo Edition map Fenglin Volcano is one. A block that does not decompress, and records that end inside a record, still stop the load.
