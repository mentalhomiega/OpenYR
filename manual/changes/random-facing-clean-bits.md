---
title: Clear the unused bits of a random facing
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

A facing picked at random also stored whatever was left in memory in its unused half, and that went into saved games. The unused half is now 0.
