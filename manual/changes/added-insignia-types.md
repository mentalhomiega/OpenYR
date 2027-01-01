---
title: Choose rank insignia by weapon and passengers
category: feature
release: 0.2.0
targets:
- type: key
  id: InsigniaType
  effect: added
- type: key
  id: Insignia
  effect: changed
- type: key
  id: InsigniaFrame
  effect: changed
- type: key
  id: InsigniaFrames
  effect: changed
credit: [MentalHomiega]
---

A type can have insignia of its own for each weapon of its gunner and each number of passengers, with the endings `.Weapon1` and `.Passengers0` and so on for `Insignia`, `InsigniaFrame` and `InsigniaFrames`. `InsigniaType` takes a whole set from a section that `[InsigniaTypes]` lists. `InsigniaFrame` now goes before `InsigniaFrames` in every order of the keys, as in Phobos.
