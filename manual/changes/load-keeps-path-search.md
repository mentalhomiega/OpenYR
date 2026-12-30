---
title: Keep the map of routes across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

Units choose the same routes after a load as they would have without one. The search for a long way uses parts of the map that are numbered as bridges, walls and buildings come and go. A load numbered them afresh, and a unit could then take another of two equal ways.
