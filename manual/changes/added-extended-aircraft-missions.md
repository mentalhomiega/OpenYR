---
title: Extended aircraft missions (ExtendedAircraftMissions)
category: feature
release: 0.2.0
targets:
- type: key
  id: ExtendedAircraftMissions
  effect: added
- type: key
  id: ExtendedAircraftMissions.SmoothMoving
  effect: added
- type: key
  id: ExtendedAircraftMissions.EarlyDescend
  effect: added
- type: key
  id: ExtendedAircraftMissions.RearApproach
  effect: added
- type: key
  id: ExtendedAircraftMissions.UnlandDamage
  effect: added
credit: [MentalHomiega]
---

An aircraft type with `ExtendedAircraftMissions=yes` in `rulesmd.ini` (or in `[General]`) lines up on its dock before it lands: it ends a move order near its destination, starts descending before it is over the dock, and lands flying in its landing direction. Such an aircraft also keeps its guard area, circles over it, and with `ExtendedAircraftMissions.UnlandDamage` set circles with no dock to land at, taking that damage every four frames, instead of crashing at once.
