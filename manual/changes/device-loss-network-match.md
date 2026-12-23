---
title: A lost graphics card no longer slows a network match
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit: [MentalHomiega]
---

A network match runs at its usual speed for everyone while one player's graphics card restarts, as during a driver update. That player's game waited at every attempt to show a picture, which slowed the whole match, and after a minute a question on its screen stopped it.
