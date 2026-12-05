---
title: Build time from a type's own speed, cost and low power limits
category: feature
release: 0.2.0
targets:
- type: key
  id: BuildTime.Speed
  effect: added
- type: key
  id: BuildTime.Cost
  effect: added
- type: key
  id: BuildTime.LowPowerPenalty
  effect: added
- type: key
  id: BuildTime.MinLowPower
  effect: added
- type: key
  id: BuildTime.MaxLowPower
  effect: added
credit:
- MentalHomiega
---

In rulesmd.ini, an object type can set its own build time inputs: `BuildTime.Speed` in place of `[General] BuildSpeed`, `BuildTime.Cost` in place of its `Cost`, and `BuildTime.LowPowerPenalty`, `BuildTime.MinLowPower` and `BuildTime.MaxLowPower` in place of the three low power production keys. A wall with its own `BuildTime.Speed` skips `WallBuildSpeedCoefficient`. Types that set none of the keys build as before. The keys follow the Ares documentation.
