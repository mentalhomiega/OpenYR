---
title: Leave out broken tunnel lines of a map
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

A line of a map's `[Tubes]` section whose entrance or exit is off the map, or that has no step or a step in no direction, is now left out and reported in the log. Before, such a map could crash the game when a unit looked for a path.
