---
title: "Keep unloading a transport when room appears"
category: fix
release: 0.2.0
targets:
- type: system
  id: transports
  effect: changed
credit:
- MentalHomiega
---

A transport whose passengers find no free cell now keeps trying until there is room, as in Yuri's Revenge. Before, it gave up, and the passengers stayed aboard until the transport was ordered to unload again. An IFV also keeps its passenger's weapon while that passenger waits.
