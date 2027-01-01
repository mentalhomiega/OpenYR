---
title: Add Phobos keys for orders and transports
category: feature
release: 0.2.0
targets:
- type: key
  id: NoQueueUpToEnter.Buildings
  effect: added
- type: key
  id: NoQueueUpToUnload.Buildings
  effect: added
- type: key
  id: ReadyToNextMission.MovingCheck
  effect: added
- type: key
  id: BalloonHoverPathingFix
  effect: added
- type: key
  id: ReloadInTransport
  effect: added
- type: key
  id: DiscardOn.OwnerChange.IgnoreRevertOnExit
  effect: added
- type: system
  id: transport-passengers
  effect: changed
credit: [MentalHomiega]
---

`NoQueueUpToEnter.Buildings` and `NoQueueUpToUnload.Buildings` let vehicles enter and leave a structure at once. `ReadyToNextMission.MovingCheck=no` lets an order begin before the current move ends, and `BalloonHoverPathingFix` lets a hovering unit pass over whatever stands on the ground. `ReloadInTransport` lets an object reload inside a transport. `DiscardOn.OwnerChange.IgnoreRevertOnExit` keeps an effect on a passenger that returns to its own house.
