---
title: Keep orders while the connection is full
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

Orders given faster than a slow connection can confirm them now wait for the next packet. They used to be lost, which stopped the match and dropped the player who gave them.
