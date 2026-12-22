---
title: "Let a computer player replace its lost ore miners"
category: fix
release: 0.2.0
targets:
- type: system
  id: tiberium
  effect: changed
- type: key
  id: HarvestersPerRefinery
  effect: changed
credit:
- MentalHomiega
---

A computer player that loses its ore miners builds new ones again. Before, the first miner that left its war factory made the house believe that the ore had run out, for the rest of the match. A house that did run out of ore now also orders miners again once one of them harvests.
