---
title: Launch airburst and split bomblets at a tenth of their weapon's speed
category: fix
release: 0.2.0
targets:
- type: key
  id: AirburstWeapon
  effect: changed
credit: [MentalHomiega]
---

A bomblet now leaves at a tenth of its weapon's `Speed` and speeds up from there, as in the original game. Before, it left at the full speed. A bomblet that homes in on its target is not affected, because every homing projectile starts slowly.
