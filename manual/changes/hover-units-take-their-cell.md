---
title: Let a stopped hover vehicle take its cell
category: fix
release: 0.2.0
targets:
- type: system
  id: transports
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A hover vehicle that comes to a stop now marks its cell as taken, as in Yuri's Revenge. Before, the cell counted as free, so a vehicle that left the transport could be placed on top of it.
