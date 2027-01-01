---
title: Add the Phobos projectile trajectories
category: feature
release: 0.2.0
targets:
- type: system
  id: projectile-trajectories
  effect: added
- type: system
  id: projectile-flight
  effect: changed
credit: [MentalHomiega]
---

A projectile with `Trajectory=Straight`, `Bombard` or `Parabola` flies along that path, with all the keys Phobos has for it, and a projectile can have its own `Gravity`. [Projectile trajectories](/systems/projectile-trajectories/) lists them. Projectiles without these keys fly as before.
