---
title: Add Phobos keys for power surplus, sales and timers
category: feature
release: 0.2.0
targets:
- type: key
  id: EnablePowerSurplus
  effect: added
- type: key
  id: PowerSurplus.ScaleToDrainAmount
  effect: added
- type: key
  id: UndeploysInto.Sellable
  effect: added
- type: key
  id: TimerBlinkColorScheme
  effect: added
- type: system
  id: phobos-general-keys
  effect: changed
credit: [MentalHomiega]
---

`EnablePowerSurplus` makes a computer player build for the power surplus that `[AI] PowerSurplus` asks for, and `PowerSurplus.ScaleToDrainAmount` scales it with the drain. `UndeploysInto.Sellable` lets a structure that could pack up be sold. `TimerBlinkColorScheme` sets the color a timer blinks in.
