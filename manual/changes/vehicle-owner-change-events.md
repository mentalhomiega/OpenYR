---
title: Spring the destroyed-by-anything events of a vehicle that changes owner
category: fix
release: 0.2.0
targets:
- type: event
  id: TEVENT_DESTROYED_ANY
  effect: changed
- type: event
  id: TEVENT_DESTROYED_ANY_X
  effect: changed
- type: system
  id: mind-control
  effect: changed
credit: [MentalHomiega]
---

A vehicle that a mind control weapon, the psychic dominator, a trigger action or a team script gives to another house now offers `Destroyed by anything` and its no-infiltrate form to its tag, as in Yuri's Revenge. Before, only structures, aircraft and infantry did, so a trigger that waited for the player to take a tagged vehicle over never fired. In Mental Omega this blocked the first objective of Epsilon 1, Peacekeeper.
