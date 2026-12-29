---
title: Name the callers in the synchronization logs of the 64-bit build
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit: [MentalHomiega]
---

The 64-bit build kept only half of the address of each call it recorded for `SYNC_H*.LOG`, so every caller read `extern:` and could not be looked up. The log now gives the offset in the game, the address in the map file and, with symbols, the name.
