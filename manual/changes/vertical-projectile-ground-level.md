---
title: Set off standing vertical projectiles at ground level
category: fix
release: 0.2.0
targets:
- type: key
  id: Vertical
  effect: changed
credit: [MentalHomiega]
---

A `Vertical` projectile that stands still or passes a unit now goes off where it is, also on ground of height 0. Before, one fired at its own cell never went off there. In Mental Omega this kept the Thor Gunship's deploy ability from giving its armor bonus.
