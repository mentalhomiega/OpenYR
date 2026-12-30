---
title: Start a LAN match with the room's last settings
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit: [MentalHomiega]
---

When a packet was lost in the last moments before a LAN match started, an older setting of the room that was sent again could reach a guest after the last one, and the match went out of sync at the start. The host now lets every earlier setting arrive before it sends the final ones.
