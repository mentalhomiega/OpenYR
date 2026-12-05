---
title: Extended aircraft return to their guard area after an attack
category: fix
release: 0.2.0
targets:
- type: key
  id: ExtendedAircraftMissions
  effect: changed
credit: [MentalHomiega]
---

An aircraft with `ExtendedAircraftMissions` on an area guard now goes back to guarding its area after an attack that leaves it ammunition, as with Phobos; before, it flew back to its dock. It also keeps guarding the area once it climbs to its flight level; before, the area guard ended there and the aircraft flew back to its dock.
