---
title: "Leave out units that cannot take orders from a selection box"
category: fix
release: 0.2.0
targets:
- type: system
  id: band-selection
  effect: changed
credit:
- MentalHomiega
---

A selection box now passes over a unit that is shut down for lack of its control structure, a vehicle in a tank bunker, and one that is still being let out of a structure, as in Yuri's Revenge. The next and previous object keys pass over them too.
