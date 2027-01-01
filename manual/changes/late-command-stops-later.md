---
title: Wait for a missing command only when it could be due
category: performance
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- FridgeRr
---

When a packet arrives before an older packet with commands, a network match now goes on until the first frame the missing command could run on. Before, it stopped at once, even when that frame was many frames away. Links whose packets often arrive out of order gain the most. The frame each command runs on does not change.
