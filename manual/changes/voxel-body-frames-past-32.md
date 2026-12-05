---
title: Draw a vehicle's voxel frames from 32 on with their own pictures
category: fix
release: 0.2.0
targets:
- type: format
  id: vxl-hva
  effect: changed
credit:
- MentalHomiega
---

A vehicle whose `.HVA` has more than 32 frames now shows frames 32 onward as they are. Before, its frames from 32 on could show the cached picture of a vehicle of the same type at the next facing, and a vehicle standing at that facing could show a frame of the moving one. Yuri's Revenge shows frames 0 onward in their place.
