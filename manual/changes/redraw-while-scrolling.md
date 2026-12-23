---
title: Old map pieces left behind while scrolling
category: fix
release: 0.2.0
targets:
- type: system
  id: high-frame-rate-drawing
  effect: changed
credit: [MentalHomiega]
---

A change to the map, such as a wall that is sold, is redrawn at its own place when the view scrolls in the same game frame. The redraw used to be off by the distance scrolled, which could leave a slice of the old picture on the map.
