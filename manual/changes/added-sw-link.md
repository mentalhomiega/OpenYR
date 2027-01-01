---
title: Link superweapons to each other (SW.Link)
category: feature
release: 0.2.0
targets:
- type: key
  id: SW.Link
  effect: added
- type: key
  id: SW.Link.Grant
  effect: added
- type: key
  id: SW.Link.Ready
  effect: added
- type: key
  id: SW.Link.Reset
  effect: added
- type: key
  id: SW.Link.RollChances
  effect: added
- type: key
  id: SW.Link.RandomWeights
  effect: added
- type: key
  id: Message.LinkedSWAcquired
  effect: added
- type: key
  id: EVA.LinkedSWAcquired
  effect: added
credit: [MentalHomiega]
---

A superweapon in `rulesmd.ini` can set `SW.Link` to grant, charge or reset other superweapons of its owner when it fires, with a message and an EVA line for a weapon it grants.
