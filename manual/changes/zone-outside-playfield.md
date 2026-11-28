---
title: Give a cell outside the playfield no movement zone instead of reading past the zone table
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A move toward a cell of the map grid outside the playfield no longer reads past the cell zone table. Such a cell has no zone, so it is never in the same zone as a cell on the playfield. Before, the read could crash the game, as it did on a large Mental Omega Gedo Edition co-op mission, or answer with a value that differed from one run to the next.
