---
title: Treat a negative Sight as no sight
category: fix
release: 0.2.0
targets:
- type: key
  id: Sight
  effect: changed
credit: [MentalHomiega]
---

A map or mod that set `Sight=` or `AttackingAircraftSightRange=` below zero could crash the match as soon as the object looked around. Such an object now sees nothing, as with `Sight=0`.
