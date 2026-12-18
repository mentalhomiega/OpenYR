---
title: Let rules set the speed of a vehicle crushing sandbags (CrushSpeed)
category: feature
release: 0.2.0
targets:
- type: key
  id: CrushSpeed
  effect: added
credit: [MentalHomiega]
---

`[CombatDamage]` `CrushSpeed` sets the fraction of its full speed that a vehicle with `Accelerates=yes` keeps while it crushes sandbags. Rules that leave it out give 1.0, no slowdown: runs of the real Yuri's Revenge and Mental Omega crossed sandbags at full speed, while the 0.2 of the drive code crawled.
