---
title: Add Phobos warheads that burst on every object or land their firer
category: feature
release: 0.2.0
targets:
- type: system
  id: warhead-effects
  effect: changed
- type: key
  id: DetonateOnAllMapObjects
  effect: added
- type: key
  id: DetonateOnAllMapObjects.Full
  effect: added
- type: key
  id: DetonateOnAllMapObjects.AffectsTarget
  effect: added
- type: key
  id: DetonateOnAllMapObjects.AffectsHouse
  effect: added
- type: key
  id: DetonateOnAllMapObjects.AffectTypes
  effect: added
- type: key
  id: DetonateOnAllMapObjects.IgnoreTypes
  effect: added
- type: key
  id: DetonateOnAllMapObjects.RequireVerses
  effect: added
- type: key
  id: UnlimboDetonate
  effect: added
- type: key
  id: UnlimboDetonate.ForceLocation
  effect: added
- type: key
  id: UnlimboDetonate.KeepTarget
  effect: added
- type: key
  id: UnlimboDetonate.KeepSelected
  effect: added
credit: [MentalHomiega]
---

A warhead can burst on every object of the map that fits a description, and it can put a firer that left the map with its shot down where the shot bursts. [Warhead conditions and effects](/systems/warhead-effects/#shots-that-strike-everywhere-or-carry-their-firer) describes the keys.
