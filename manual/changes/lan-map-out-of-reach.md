---
title: Say in the LAN lobby when a player cannot get the map
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A LAN host can send a map only when its file name has at most 12 characters. A player who lacks a map that cannot be sent now reads so in the lobby and cannot accept, and the host cannot start until the player has the map or the host picks another. Before, the match started without that player after long waits.
