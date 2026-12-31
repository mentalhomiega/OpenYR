---
title: Soldiers keep their path while they look for targets
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

A soldier that looks around for a target on its way, as on an attack-move or in the attack of a computer player, no longer drops its path each time it finds nobody. It searched a new one every few steps, and on some maps soldiers turned back and forth between two cells for minutes. The original game keeps the path.
