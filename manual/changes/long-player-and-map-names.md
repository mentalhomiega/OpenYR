---
title: Handle long map and player names in network games
category: fix
release: 0.2.0
targets:
- type: system
  id: network-packet-validation
  effect: changed
credit:
- MentalHomiega
---

Hosting a LAN game on a map with a long file name no longer writes past the memory kept for it, and neither does the message about a player with a very long name who leaves. A start message of a CnCNet room with a name of more than 63 bytes is refused.
