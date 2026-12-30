---
title: Save the target of an EMP cannon that is about to fire
category: fix
release: 0.2.0
targets:
- type: system
  id: emp-pulse
  effect: changed
credit: [MentalHomiega]
---

A game saved between the order to an EMP cannon and its shot lost the cannon's own target. When several cannons were about to fire, the loaded game sent all their pulses to the last target chosen. Each cannon now keeps its target through a save.
