---
title: Send harvesters to nearer ore after unloading (HarvesterScanAfterUnload)
category: feature
release: 0.2.0
targets:
- type: key
  id: HarvesterScanAfterUnload
  effect: added
credit: [MentalHomiega]
---

With `HarvesterScanAfterUnload=yes`, a harvester that has unloaded now goes to the nearest ore when that is closer than the ore it last mined, as Phobos does. Harvesters without the key go back to their last ore as before.
