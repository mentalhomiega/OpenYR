---
title: Deliver structures off the map (LimboDelivery)
category: feature
release: 0.2.0
targets:
- type: key
  id: LimboDelivery.Types
  effect: added
- type: key
  id: LimboDelivery.IDs
  effect: added
- type: key
  id: LimboDelivery.RollChances
  effect: added
- type: key
  id: LimboDelivery.RandomWeights
  effect: added
- type: key
  id: LimboKill.IDs
  effect: added
- type: key
  id: LimboKill.Counts
  effect: added
- type: key
  id: LimboKill.AffectsHouse
  effect: added
- type: key
  id: LimboKill.Affected
  effect: added
credit: [MentalHomiega]
---

A superweapon in `rulesmd.ini` can set `LimboDelivery.Types` to give its owner structures that work without standing on the map. `LimboKill.IDs` removes them again.
