---
title: Bring a team's aircraft to the exact cell of its move
category: fix
release: 0.2.0
targets:
- type: key
  id: BalloonHover
  effect: changed
- type: system
  id: ai-team-execution
  effect: changed
credit: [MentalHomiega]
---

A team aircraft whose waypoint is water or holds a building now flies to the waypoint, as in Yuri's Revenge, when its type has `BalloonHover=yes`. It used to stop over the nearest clear cell, and its team script never went on to the next step. The Paradox Engine now reaches the landing pad in Mental Omega's Withershins mission and crosses the river in Bottleneck.
