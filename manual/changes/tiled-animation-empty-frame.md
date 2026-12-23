---
title: Tiled animation with an empty first frame
category: fix
release: 0.2.0
targets:
- type: key
  id: Tiled
  effect: changed
credit: [MentalHomiega]
---

A `Tiled=yes` animation whose first frame has no pixels draws nothing. The game used to stop responding when one came into view.
