---
title: Let a type conversion change the locomotor
category: bugfix
release: 0.2.0
targets:
- type: key
  id: Convert.Script
  scope: unittype
  effect: changed
- type: key
  id: Convert.Deploy
  effect: changed
- type: key
  id: Convert.Water
  scope: unittype
  effect: changed
credit: [MentalHomiega]
---

A vehicle that converts to a type with another `Locomotor` now takes on the new locomotor where it stands, as Ares does, instead of staying as it was. A mission that converts a fleet from jumpjet to teleport and back, such as the Stardust of Mental Omega Epsilon 24, now reaches its final form.
