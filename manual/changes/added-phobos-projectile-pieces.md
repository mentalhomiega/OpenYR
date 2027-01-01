---
title: Add the Phobos keys for shrapnel, bomblets, terrain and parachutes
category: feature
release: 0.2.0
targets:
- type: system
  id: projectile-pieces
  effect: added
- type: system
  id: projectile-flight
  effect: changed
credit: [MentalHomiega]
---

Projectiles can fire a `ReturnWeapon` at the firer, aim their bomblets and shrapnel, be stopped by land or water, and drop on a parachute, with the keys Phobos has for it. [Projectile pieces, terrain and parachutes](/systems/projectile-pieces/) lists them. A projectile with `Level=yes` bursts at the first tile that is not water, as in the original game.
