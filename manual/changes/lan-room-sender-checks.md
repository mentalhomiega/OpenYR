---
title: Check who sends a LAN room's refusals and preview requests
category: fix
release: 0.2.0
targets:
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

A guest in a LAN room, and a player who asks to join one, takes a refusal only from the room's host. Before, a refusal from any machine on the network closed the room for a guest and for the host. A host sends the preview of a random map only to players in its room, and refuses a player whose name is empty or holds a comma or colon, which would spoil the options for everyone.
