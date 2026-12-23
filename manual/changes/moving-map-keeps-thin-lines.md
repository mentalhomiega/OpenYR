---
title: Stop fences flickering while the map moves
category: fix
release: 0.2.0
targets:
- type: system
  id: map-zoom
  effect: changed
credit:
- MentalHomiega
---

Fences, railings, windows and other one pixel wide art no longer turn thinner, thicker, lighter and darker while the map moves, in the battle behind the main menu and in a game. The battle behind the menu still flickered with vehicle sharpness (`GpuVoxelScale`) set above the zoom, as the Smooth graphics preset does, and at window sizes that show the map at a fraction, such as 2560x1440.

The map now moves by whole screen pixels at every zoom, so each part of it keeps its look from frame to frame.
