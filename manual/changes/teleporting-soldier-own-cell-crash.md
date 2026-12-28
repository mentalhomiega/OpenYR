---
title: Fix a crash when a teleporting soldier is placed on the cell it jumps to
category: fix
release: 0.2.0
targets:
- type: key
  id: Teleporter
  effect: changed
credit: [MentalHomiega]
---

A soldier that teleports, such as a Chrono Legionnaire, clears the cell it jumps to when it gets the order while it is being placed. If it stood on that cell itself, it was ordered to move off, cleared the cell again, and so on until the game crashed. The cell is now cleared once.
