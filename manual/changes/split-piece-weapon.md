---
title: Give split projectiles their weapon's range
category: fix
release: 0.2.0
targets:
- type: key
  id: Splits
  effect: changed
- type: key
  id: ProjectileRange
  effect: changed
credit: [MentalHomiega]
---

The pieces of a [`Splits=yes`](/keys/splits/) projectile now carry the weapon that supplies them, so its [`ProjectileRange=`](/keys/projectilerange/) and its other keys reach them, as they already did for the pieces of an [`Airburst=yes`](/keys/airburst/) projectile.
