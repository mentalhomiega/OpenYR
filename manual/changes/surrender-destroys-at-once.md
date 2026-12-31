---
title: Destroy the forces of a surrendering player at once
category: fix
release: 0.2.0
targets:
- type: key
  id: SavourDelay
  effect: changed
- type: system
  id: leaving-a-match
  effect: changed
credit: [MentalHomiega]
---

The units and structures of a player who surrenders are now destroyed on that player's next turn, as in Yuri's Revenge. Before, they stood for the time of `SavourDelay` first, six seconds with the game's own rules.
