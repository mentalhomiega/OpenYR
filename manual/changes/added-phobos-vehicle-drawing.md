---
title: Add the Phobos keys for how vehicles look
category: feature
release: 0.2.0
targets:
- type: system
  id: object-drawing
  effect: changed
- type: key
  id: AirstrikeLineColor
  scope: global-rules
  effect: added
- type: key
  id: AirstrikeLineColor
  scope: technotype
  effect: added
- type: key
  id: OreGathering.Anims
  effect: added
- type: key
  id: OreGathering.FramesPerDir
  effect: added
- type: key
  id: OreGathering.Tiberiums
  effect: added
- type: key
  id: WaterImage.ConditionYellow
  effect: added
- type: key
  id: WaterImage.ConditionRed
  effect: added
- type: key
  id: FireUp.ResetInRetarget
  effect: added
- type: key
  id: JumpjetTilt
  scope: global-rules
  effect: added
- type: key
  id: JumpjetTilt
  scope: technotype
  effect: added
- type: key
  id: JumpjetTilt.ForwardAccelFactor
  scope: global-rules
  effect: added
- type: key
  id: JumpjetTilt.ForwardAccelFactor
  scope: technotype
  effect: added
- type: key
  id: JumpjetTilt.ForwardSpeedFactor
  scope: global-rules
  effect: added
- type: key
  id: JumpjetTilt.ForwardSpeedFactor
  scope: technotype
  effect: added
- type: key
  id: JumpjetTilt.SidewaysRotationFactor
  scope: global-rules
  effect: added
- type: key
  id: JumpjetTilt.SidewaysRotationFactor
  scope: technotype
  effect: added
- type: key
  id: JumpjetTilt.SidewaysSpeedFactor
  scope: global-rules
  effect: added
- type: key
  id: JumpjetTilt.SidewaysSpeedFactor
  scope: technotype
  effect: added
credit: [MentalHomiega]
---

Harvesters can have sparkles of their own for each kind of ore, damaged vehicles on land and water a picture of their own, and flying vehicles lean as they move. `AirstrikeLineColor` colors the line of an airstrike designator, and `LaserTargetColor` and `Image.ConditionYellow` now work for the types they are documented for. A vehicle with a shape fires on the frame `FireUp` names.
