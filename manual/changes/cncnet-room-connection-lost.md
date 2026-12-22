---
title: Close a CnCNet room when the connection drops
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

When the connection to the chat server drops, the room closes and the lobby says why. The room used to stay open with buttons that did nothing.
