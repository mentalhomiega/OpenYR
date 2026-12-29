---
title: Shorten the stop for a save
category: performance
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
breaking: false
credit:
- FridgeRr
---

A match stands still while the game collects a save. That stop is now about a fifth as long: 17 to 20 ms in place of 83 to 87 ms in a large Yuri's Revenge match, and 31 to 39 ms in place of 154 to 183 ms in Mental Omega, on the same PC. The files are the same, so saves from earlier builds of this format still load, and those builds load the new ones.
