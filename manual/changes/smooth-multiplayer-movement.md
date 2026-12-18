---
title: Multiplayer units no longer jitter while moving
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit: [MentalHomiega]
---

With motion smoothing on, a moving unit no longer jumps forward and back when the game waits for another player's data. The wait now draws units part way along their move, and the rest of the game frame goes on from there.
