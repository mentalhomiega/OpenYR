---
title: Give links with much jitter a longer look-ahead
category: performance
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- FridgeRr
---

The adaptive timing, the default of the built-in CnCNet lobby, and the measured look-ahead now take into account how late each player's packets come, and not only the average round trip. A link with much jitter gets a longer look-ahead and waits less often. A steady link keeps the look-ahead it had. Games under the default timing are unchanged.
