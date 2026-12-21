---
title: Skip other houses' objects first when a team recruits
category: performance
release: 0.2.0
targets:
- type: system
  id: ai-team-production
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A team that is short of members looks through every soldier, vehicle or aircraft in the game for the nearest one it may take. It used to work out the distance of each before testing whether the object belongs to the team's house; another house's object is now skipped first. The team takes the same members. Late in the Mental Omega mission ETOTAL, recruiting fell from 6.8% to 2.7% of the game logic.
