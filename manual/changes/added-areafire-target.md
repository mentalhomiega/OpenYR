---
title: Let AreaFire weapons strike the firer or a random cell (AreaFire.Target)
category: feature
release: 0.2.0
targets:
- type: key
  id: AreaFire.Target
  effect: added
credit: [MentalHomiega]
---

An `AreaFire=yes` weapon can now strike the firer itself or a random cell in range with `AreaFire.Target`, as in Phobos, and its `CanTarget` and `CanTargetHouses` apply to the cell it strikes. Weapons without these keys strike the firer's cell as before.
