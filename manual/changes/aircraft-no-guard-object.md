---
title: Give aircraft a move order instead of guarding an object
category: fix
release: 0.2.0
targets:
- type: enum
  id: ActionType
  effect: changed
- type: key
  id: ExtendedAircraftMissions
  effect: changed
credit: [MentalHomiega]
---

Holding the guard-area keys over an object with an aircraft selected now shows the move cursor and moves the aircraft there, as in Yuri's Revenge. Before, the aircraft was put on area guard over the object. An aircraft with the Phobos key `ExtendedAircraftMissions=yes` still guards the object, as with Phobos.
