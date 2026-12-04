---
title: Add Ares Wave.IsLaser and draw Wave.IsBigLaser
category: feature
release: 0.2.0
targets:
- type: key
  id: Wave.IsLaser
  effect: added
- type: key
  id: Wave.IsBigLaser
  scope: weapontype
  effect: changed
credit: [MentalHomiega]
---

A weapon with `Wave.IsLaser=yes` or `Wave.IsBigLaser=yes` draws a see-through violet laser band from the firer to the target with each shot. `Wave.IsBigLaser` was read before but drew nothing. Weapons that set neither key are unchanged.
