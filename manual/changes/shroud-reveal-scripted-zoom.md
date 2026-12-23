---
title: Shroud revealed as a scripted zoom begins
category: fix
release: 0.2.0
targets:
- type: system
  id: map-zoom
  effect: changed
- type: system
  id: map-visibility
  effect: changed
credit: [MentalHomiega]
---

Cells that a mission or a unit reveals in the same game frame as a scripted zoom of the view now show at once. They kept their black shroud until the player scrolled them off the screen.
