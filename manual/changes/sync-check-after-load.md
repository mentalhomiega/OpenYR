---
title: Check a loaded network match for differences again
category: fix
release: 0.2.0
targets:
- type: system
  id: out-of-sync-recovery
  effect: changed
credit:
- MentalHomiega
---

After a load, the machines of a network match compare their games again from 256 frames on. The check used to stay off for as long as the match had run before the save.
