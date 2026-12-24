---
title: Say in the game lists why a lobby shows no games
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit: [MentalHomiega]
---

While the online lobby has no server, the middle of its game list reads **Connecting...** or **Cannot connect**, and after a failure **Try Again** asks the servers at once. When the LAN lobby finds no game, it now adds that the firewall must allow OpenYR and that all players need the same version. Before, the online list stayed blank and the only sign was small text at the top right.
