---
title: Spawn a warhead's particle in its own system type
category: fix
release: 0.2.0
targets:
- type: key
  id: Particle
  effect: changed
  scope: warheadtype
credit:
- MentalHomiega
---

A warhead whose `Particle=` names a gas-behaviour particle system now spawns that system's own particle. It used to spawn the poison cloud picture, so Mental Omega's ice, rage and barrier effects drew grey clouds.
