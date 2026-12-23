---
title: Read fractions at the nearest value in Ares rules
category: fix
release: 0.2.0
targets:
- type: key
  id: PercentAtMax
  effect: changed
credit: [MentalHomiega]
---

With Ares rules, `PercentAtMax` and a few other multipliers now hold the nearest value single precision allows, as in Mental Omega. Yuri's Revenge cuts them off, so damage near the edge of a blast could be one point too high or too low. Stock rules are unchanged.
