---
title: Add the Phobos keys for wakes
category: feature
release: 0.2.0
targets:
- type: system
  id: object-drawing
  effect: changed
- type: key
  id: Wake
  scope: technotype
  effect: added
- type: key
  id: Wake.Grapple
  effect: added
- type: key
  id: Wake.Sinking
  effect: added
- type: key
  id: MakesWake
  effect: added
- type: key
  id: WalkLocomotorMakesWake
  effect: added
- type: key
  id: DriveLocomotorMakesWake
  effect: added
- type: key
  id: HoverLocomotionClassMakesWake
  effect: added
- type: key
  id: HoverLocomotorMakesWake
  effect: added
- type: key
  id: ShipLocomotionClassMakesWake
  effect: added
- type: key
  id: ShipLocomotorMakesWake
  effect: added
credit: [MentalHomiega]
---

A type can have a wake of its own for moving, sinking and the grip of a squid, or none. Keys in `[AudioVisual]` turn wakes on or off for each locomotor.
