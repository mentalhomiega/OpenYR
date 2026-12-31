---
title: Make engineers damage enemy structures that are too strong to capture
category: fix
release: 0.2.0
targets:
- type: key
  id: EngineerCaptureLevel
  effect: changed
- type: key
  id: EngineerDamage
  effect: changed
- type: key
  id: EngineerAlwaysCaptureTech
  effect: changed
- type: system
  id: capture
  effect: changed
credit:
- MentalHomiega
---

In a skirmish or multiplayer game with the Multi Engineer option on, an engineer who enters an enemy structure above `EngineerCaptureLevel` takes `EngineerDamage` of its full strength off it, and captures it only at or below the level, as in Ares. Both keys used to change the pointer alone. Tech structures are still captured at once, unless `EngineerAlwaysCaptureTech=no`.

This changes Mental Omega, which sets 34% damage and a level of 35% and has the option on: an enemy structure at full strength takes three engineers, or one after it has been shot down to 35%. In campaign missions, on its cooperative maps and with the option off, one engineer captures as before. Rules that set neither key, such as those of Yuri's Revenge, play as before.

The Tactician computer player sends as many engineers into a structure as it takes, and otherwise waits until its attack has damaged the structure enough.
