---
title: "Take a tank out of a Tank Bunker by deploying it"
category: fix
release: 0.2.0
targets:
- type: system
  id: tank-bunkers
  effect: changed
credit:
- MentalHomiega
---

A vehicle in a bunker now leaves it by the deploy order alone, given with the Deploy key or a click on the selected vehicle, as in Yuri's Revenge. It drives out along the original's exit track to a free cell southwest of the bunker. It takes no move order, does not drive out after a target beyond its reach, and a selection box passes over it. Before, any move order took it out, and the deploy order did nothing.

The vehicle also survives the destruction of its bunker, and drives onto the bunker's southwest cell when the bunker is destroyed, sold or erased.
