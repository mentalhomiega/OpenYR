---
title: Stop a dug-in Desolator from taking enemies as targets
category: fix
release: 0.2.0
targets:
- type: key
  id: AreaFire
  effect: changed
credit: [MentalHomiega]
---

An object on guard that is about to use an `AreaFire` second weapon, such as a dug-in Desolator or Yuri, no longer looks for a target. The Desolator renews its radiation when the old radiation fades, not when an enemy comes near, and a computer team that sends it to deploy beside enemies makes it fire its beam, as in the original.

An object with an `AreaFire` first weapon does look for a target on guard now, unless it has `SprayAttack=yes`.
