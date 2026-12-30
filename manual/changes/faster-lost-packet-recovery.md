---
title: Shorten the waits after a lost packet
category: performance
release: 0.2.0
targets:
- type: system
  id: network-transport-timing
  effect: changed
credit:
- FridgeRr
---

A lost command holds up a network match for less time. Each packet with commands is now sent again after 50, 100 and 150 ms until the other player confirms it, instead of after 100 ms or more, and later resends are at most 200 ms apart unless the link itself is slower. After a short dropout of the connection, waiting players also continue sooner. On a link slower than 50 ms, this sends a little more data.
