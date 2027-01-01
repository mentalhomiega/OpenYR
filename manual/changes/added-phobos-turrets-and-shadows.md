---
title: Add the Phobos keys for extra turrets and voxel shadows
category: feature
release: 0.2.0
targets:
- type: system
  id: object-drawing
  effect: changed
- type: key
  id: ExtraTurretCount
  effect: added
- type: key
  id: ExtraBarrelCount
  effect: added
- type: key
  id: BarrelOffset
  effect: added
- type: key
  id: BarrelOverTurret
  effect: added
- type: key
  id: BurstPerTurret
  effect: added
- type: key
  id: DrawTurretShadow
  effect: added
- type: key
  id: TurretShadow
  effect: added
- type: key
  id: ShadowIndices
  effect: added
- type: key
  id: ShadowIndex.Frame
  effect: added
- type: key
  id: ShadowIndices.Frame
  effect: added
- type: key
  id: AirShadowBaseScale
  effect: added
- type: key
  id: HeightShadowScaling
  effect: added
- type: key
  id: HeightShadowScaling.MinScale
  effect: added
- type: key
  id: ShadowSizeCharacteristicHeight
  effect: added
credit: [MentalHomiega]
---

A voxel vehicle can have several turrets and barrels, which take turns in a burst. Several sections of a voxel and its turrets can cast shadows, and shadows can get smaller with the height.
