---
title: Wait for lost orders in long network matches
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A network match counts the orders each player has sent, and the count starts again after 65,535. The game no longer stops waiting for a lost order after that, which could end a long match with "Packet received too late".
