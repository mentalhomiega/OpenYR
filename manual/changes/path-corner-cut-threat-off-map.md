---
title: Give a cell off the map no threat when a path cuts a corner
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit:
- MentalHomiega
---

A soldier whose path ran through a tunnel no longer crashes the game while the path is straightened. The corner cutting worked out cells far off the map after the tunnel, and the threat check for such a cell read outside the house's table of regions. gamemd reads other fields of the house there; the game now counts a cell off the map as having no threat.
