---
title: Let shrapnel go off on bare ground and structures (Shrapnel.AffectsGround, Shrapnel.AffectsBuildings)
category: feature
release: 0.2.0
targets:
- type: key
  id: Shrapnel.AffectsGround
  effect: added
- type: key
  id: Shrapnel.AffectsBuildings
  effect: added
credit: [MentalHomiega]
---

A projectile's `ShrapnelWeapon` can now go off when it hits a cell with no object or a structure, as Phobos allows with `Shrapnel.AffectsGround` and `Shrapnel.AffectsBuildings`. Projectiles without the keys throw shrapnel as before.
