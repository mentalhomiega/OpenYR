---
title: Fix a freeze after a transport unloads a hovering jumpjet
category: fix
release: 0.2.0
targets:
- type: key
  id: JumpjetHeight
  effect: changed
credit: [MentalHomiega]
---

A jumpjet that hovered inside an open-topped transport stayed on record in the cell where it got out, even after it had flown off and been destroyed. The game froze when a unit later came to that cell. In Mental Omega this happened with the addon that the Cyclops Walker carries.
