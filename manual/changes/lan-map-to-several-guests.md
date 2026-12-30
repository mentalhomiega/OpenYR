---
title: Send a LAN map to each guest on its own
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A LAN host that sends its map to several guests now keeps the blocks for each guest apart, and the transfer runs for as long as the guests answer. Before, all guests together had one minute, and a guest that dropped out held up the others until that minute was over, so they did not get the map. A guest that stops answering is now left out after ten seconds.
