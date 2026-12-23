---
title: Let harvesters use a refinery that stands on the edge of the map
category: fix
release: 0.2.0
targets:
- type: system
  id: tiberium
  effect: changed
credit: [MentalHomiega]
---

A harvester never unloaded at a refinery whose corner cell lay outside the play area. It stood full on the ore field for the rest of the game. The check that a harvester can drive to a building now looks at the building's middle cell, as in Yuri's Revenge, and not at its corner cell. The War Miners the player gets at the start of the Mental Omega mission Fatal Impact stood still because of this.
