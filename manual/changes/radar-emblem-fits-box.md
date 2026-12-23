---
title: Fit the faction emblem inside the radar box of the modern panel
category: fix
release: 0.2.0
targets:
- type: system
  id: sidebar
  effect: changed
credit: [MentalHomiega]
---

On a tall map the faction emblem hung over the edge of the modern build panel, and after a transmission the lower part of the picture stayed under it. The radar box takes the map's shape, while the emblem has the shape of the classic sidebar. The box is now cleared first, and the emblem and its opening animation are drawn as large as fits, in the middle.
