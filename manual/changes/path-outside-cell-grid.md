---
title: Find no path to or from a cell outside the cell grid
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A path search that starts or ends on a cell outside the map's cell grid now finds no path, and the first ten such searches are written to the debug log. Before, the search read past the cell array, which crashed the game on a large Mental Omega Gedo Edition co-op mission.
