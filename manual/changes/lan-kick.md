---
title: Remove a kicked player from a LAN game
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

Kick Player in the LAN lobby works again. The message to the kicked player was too short, so that player's game ignored it and stayed in the room.
