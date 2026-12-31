---
title: Resend lost commands faster while a match waits
category: performance
release: 0.2.0
targets:
- type: system
  id: network-transport-timing
  effect: changed
credit:
- FridgeRr
---

While a network match waits for a player, each unconfirmed packet with commands is now sent again every 100 ms. Before, the later copies were about half a second apart on a slow link, so a command that lost several copies in a row could stop the match for a second or more. Outside a wait nothing changes.
