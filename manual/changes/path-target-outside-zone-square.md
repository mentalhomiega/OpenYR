---
title: Keep the path search inside the zone tables for a target at the edge of the map
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A vehicle that closed in on a target standing outside the playfield square, at the very edge of the map, no longer crashes the game. The path search looked the target's cell up in the zone tables with an index past their end. As in gamemd, an index outside a table now stands for the table's nearest record, the first or the last, so the search runs on and finds no route to the cell.
