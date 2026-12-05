---
title: Unload transports at once or onto water (NoQueueUpToUnload, AmphibiousUnload)
category: feature
release: 0.2.0
targets:
- type: key
  id: NoQueueUpToUnload
  effect: added
- type: key
  id: AmphibiousUnload
  effect: added
credit: [MentalHomiega]
---

A vehicle transport with `NoQueueUpToUnload=yes` in `rulesmd.ini` (or in `[General]`) puts all its passengers out in one frame. With `AmphibiousUnload=yes` it unloads onto the cells its first passenger's speed type can cross, such as water for a hover passenger.
