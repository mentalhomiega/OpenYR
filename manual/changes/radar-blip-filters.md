---
title: Match the radar blips of neutral, radar-invisible and fogged objects
category: fix
release: 0.2.0
targets:
- type: key
  id: RadarVisible
  effect: changed
- type: key
  id: RadarInvisible
  effect: changed
- type: system
  id: cloaking
  effect: changed
credit:
- MentalHomiega
---

The radar no longer draws civilian buildings, cars and other Insignificant objects of the Neutral house, unless their type is `RadarVisible=yes` like the oil derricks and airports. `RadarVisible=yes` no longer shows an object through fog of war or cloaking. A `RadarInvisible=yes` object now stays off the radar of players not allied to its owner. [The radar test](/systems/cloaking/#on-the-radar) gives the full rules.
