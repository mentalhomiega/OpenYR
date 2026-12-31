---
title: Waypoints added to a running plan wait for their own start
category: fix
release: 0.2.0
targets:
- type: command
  id: PlanningMode
  effect: changed
credit: [MentalHomiega]
---

Waypoints given to a unit that still follows an earlier plan start only when planning mode ends, as in Yuri's Revenge. The unit went on to the new waypoints as soon as its earlier plan was done, while planning mode was still on.
