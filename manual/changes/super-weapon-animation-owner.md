---
title: Give SW.Animation the house that fires the super weapon
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.Animation
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

The animation of [`SW.Animation`](/keys/sw.animation/) belongs to the firing house, so an `AffectsAllies=no` weapon of the animation spares that house and its allies.
