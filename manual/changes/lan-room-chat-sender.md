---
title: Show only the chat of a LAN room's players in the room
category: fix
release: 0.2.0
targets:
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

A LAN room now shows a chat message only when it comes from the address and the name of a player in the room. Before, any machine on the network that named the room's game could write in it under any name. The chat of the game list still shows everybody.
