---
title: Board a transport at once or on water (NoQueueUpToEnter, AmphibiousEnter)
category: feature
release: 0.2.0
targets:
- type: key
  id: NoQueueUpToEnter
  effect: added
- type: key
  id: NoQueueUpToEnter.BoardDistance
  effect: added
- type: key
  id: AmphibiousEnter
  effect: added
credit: [MentalHomiega]
---

A vehicle transport with `NoQueueUpToEnter=yes` in `rulesmd.ini` (or in `[General]`) takes soldiers and vehicles aboard as soon as they come within `NoQueueUpToEnter.BoardDistance` of it. With `AmphibiousEnter=yes` it stays where it is when it stands on water and its passengers come to it, instead of driving to them.
