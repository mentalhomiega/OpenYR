---
title: Let an EMP stun the unit that set it off
category: fix
release: 0.2.0
targets:
- type: system
  id: emp-pulse
  effect: changed
credit: [MentalHomiega]
---

A warhead with `EMP.Duration` that goes off on its own firer now stuns it, like any other unit in the blast whose owner the warhead affects. Before, the firer was always spared. In Mental Omega the M.A.D.M.A.N. can no longer drive away once it counts down.
