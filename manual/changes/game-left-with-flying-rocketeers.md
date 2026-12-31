---
title: Keep a game left with flying Rocketeers out of the next match
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit: [MentalHomiega]
---

Leaving a game while a Rocketeer or another flying soldier was in the air could change the random numbers of the game after it, and so could one flying in the battle behind the menus. A LAN match started after that could be out of sync from its first frames. A new game now always starts with the numbers its seed gives.
