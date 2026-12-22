---
title: Set the network timing from all sixteen players
category: fix
release: 0.2.0
targets:
- type: system
  id: network-transport-timing
  effect: changed
credit:
- MentalHomiega
---

In matches of more than eight people, the connection and speed of the ninth player and later ones now count when the game sets the delay of orders.
