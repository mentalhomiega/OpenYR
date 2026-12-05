---
title: Make a garrison's soldiers walk out as in Yuri's Revenge
category: fix
release: 0.2.0
targets:
- type: system
  id: garrisons
  effect: changed
credit: [MentalHomiega]
---

When a garrisoned structure is destroyed, sold or emptied, its soldiers now come out as gamemd's evacuation does. We look for a free cell on the ring around the structure, starting at the bottom right corner and going up the right side, along the bottom, along the top and down the left side, and place the last soldier in first with no target. Each soldier then scatters one step away from the structure's centre and carries on with its normal orders, where before they stood on the nearest cell and stayed there. A soldier that stays out of a garrison, because it was full, in red health or its owner's enemy, or because an assaulter has just cleared it, steps away from the structure's centre in the same way. A human player's soldier that enters a garrison forgets any order to find another.
