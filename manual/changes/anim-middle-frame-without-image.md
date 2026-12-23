---
title: Use the middle frame of animations without Image=
category: fix
release: 0.2.0
targets:
- type: key
  id: SpawnsParticle
  scope: animtype
  effect: changed
- type: key
  id: Crater
  scope: animtype
  effect: changed
- type: key
  id: Scorch
  effect: changed
- type: key
  id: Flamer
  effect: changed
credit: [MentalHomiega]
---

An animation without an `Image=` key now also puts out its particles, craters, scorch marks and fires on its middle frame, as the original game does. Before, only animations that name an `Image=` did, and all others acted on their first frame. Gas clouds of the Virus and the Blizzard Tank's cold therefore hurt a few frames later.
