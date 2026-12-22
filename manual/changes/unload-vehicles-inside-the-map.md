---
title: Unload transports the way Yuri's Revenge does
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

A vehicle that leaves a transport is placed on the nearest clear cell inside the playable area. Before, a transport that unloaded at the edge of the map could put a vehicle outside it, where the vehicle stayed for the rest of the game. On the Mental Omega mission ETOTAL such tanks blocked the later transports, which then searched for a path twice a frame without moving.

A passenger now leaves on a side where two cells in a row are open to it and walks to the second one. When no side has two, it takes a side with one open cell. Before, it stopped on the first cell beside the transport.
