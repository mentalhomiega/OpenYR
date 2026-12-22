---
title: Show the animation of a deferred super weapon when it is fired
category: fix
release: 0.2.0
targets:
- type: key
  id: SW.Animation
  scope: superweapontype
  effect: changed
- type: key
  id: SW.Sound
  scope: superweapontype
  effect: changed
- type: key
  id: SW.CreateRadarEvent
  scope: superweapontype
  effect: changed
- type: key
  id: SW.Deferment
  scope: superweapontype
  effect: changed
credit:
- MentalHomiega
---

`SW.Animation`, `SW.Sound` and `SW.CreateRadarEvent` now show when the weapon is fired, before the frames of [`SW.Deferment`](/keys/sw.deferment/) pass. `SW.ActivationSound` and `Message.Activate` still come with the effect.
