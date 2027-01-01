---
title: Charge super weapons with weeds
category: feature
release: 0.2.0
targets:
- type: key
  id: UseWeeds
  effect: added
- type: key
  id: UseWeeds.Amount
  effect: added
- type: key
  id: UseWeeds.StorageTimer
  effect: added
- type: key
  id: UseWeeds.ReadinessAnimationPercentage
  effect: added
- type: system
  id: superweapons
  effect: changed
credit: [MentalHomiega]
---

A super weapon with `UseWeeds=yes` charges from the weeds that its house has stored, and not with time. `UseWeeds.Amount` gives the weeds one shot takes, `WeedCapacity` when omitted. `UseWeeds.StorageTimer=yes` shows the charge on the icon, and `UseWeeds.ReadinessAnimationPercentage` gives the share of the charge at which the structure begins to get ready.
