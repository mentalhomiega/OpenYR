---
title: Adjust how structures are drawn and sound
category: feature
release: 0.2.0
targets:
- type: key
  id: Refinery.UseNormalActiveAnim
  effect: added
- type: key
  id: ZShapePointMove.OnBuildup
  effect: added
- type: key
  id: SellBuildupLength
  effect: added
- type: key
  id: IsAnimDelayedBurst
  effect: added
- type: key
  id: NoAlphaImageOnBuildup
  scope: buildingtype
  effect: added
- type: key
  id: NoAlphaImageOnBuildup
  scope: global-rules
  effect: added
- type: key
  id: DisableDamageSound
  effect: added
credit: [MentalHomiega]
---

Structures can play their normal active animations as refineries, move their depth shape while being built, change the length of their sell animation, fire a burst without waiting, hide their light while being built, and make no damage sound.
