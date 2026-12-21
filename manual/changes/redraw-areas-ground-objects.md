---
title: Animated buildings in view cost less to redraw
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

Each building in view whose picture changes, such as a gap generator, made the game walk every ground object of the map twice a frame to redraw the ground under it. The objects near the redrawn areas are now collected once a frame.
