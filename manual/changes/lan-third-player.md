---
title: Let more than two people join a local network game
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

A LAN host no longer refuses the third person who joins. The host used to compare the serial number the Tiberian Sun installer left in the registry and allowed two players with one number. No Yuri's Revenge or OpenYR install writes that number, so everyone had the same empty one.

The rule is gone, with the code that read the number. The packet keeps the 23 bytes of the number, which are now sent as zeros. A host on Beta 37 or older still refuses a third person.
