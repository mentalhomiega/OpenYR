---
title: Add cruise missiles
category: feature
release: 0.2.0
targets:
- type: key
  id: Missile.Cruise
  effect: added
- type: key
  id: Missile.TakeOffSeparation
  effect: added
- type: system
  id: spawned-aircraft
  effect: changed
credit: [MentalHomiega]
---

`Missile.Cruise` lets a custom rocket rise straight up before it climbs, and `Missile.TakeOffSeparation` sets the frames between its clouds of smoke. Both are Phobos keys. The missile of the Boomer now rises by `RaiseRate` in the same way, as in Yuri's Revenge.
