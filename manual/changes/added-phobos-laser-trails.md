---
title: Add Phobos laser trails
category: feature
release: 0.2.0
targets:
- type: key
  id: LaserTrail.Types
  effect: added
- type: key
  id: DrawType
  effect: added
- type: key
  id: FadeDuration
  effect: added
- type: key
  id: SegmentLength
  effect: added
- type: key
  id: IgnoreVertical
  effect: added
- type: key
  id: Thickness
  effect: added
- type: key
  id: IsIntense
  effect: added
- type: key
  id: CloakVisible
  effect: added
- type: key
  id: CloakVisible.DetectedOnly
  effect: added
- type: key
  id: Color
  scope: lasertrailtype
  effect: added
- type: key
  id: IsHouseColor
  scope: lasertrailtype
  effect: added
credit: [MentalHomiega]
---

Projectiles and objects can now draw Phobos laser trails from `[LaserTrailTypes]` in the art file, with a projectile's `LaserTrail.Types` and an object's `LaserTrailN` entries. [Laser trails](/systems/laser-trails/) lists what is supported. Types without the keys draw as before.
