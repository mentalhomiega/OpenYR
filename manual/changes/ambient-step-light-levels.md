---
title: Read the light levels once in an ambient light step
category: performance
release: 0.2.0
targets:
- type: key
  id: AmbientChangeStep
  effect: changed
breaking: false
credit:
- MentalHomiega
---

Each step of an ambient light change works out the brightness of every cell. The step used to look up the special lighting in force four times for each cell; it now reads the light levels once and uses them for all cells. The brightness values are the same. On the Mental Omega mission FCAPSULE the step fell from 5.7% to 3.7% of the game logic.
