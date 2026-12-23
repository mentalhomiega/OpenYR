---
title: Place tech buildings on random maps
category: fix
release: 0.2.0
targets:
- type: key
  id: NeutralTechBuildings
  effect: added
credit: [MentalHomiega]
---

Random maps now hold up to four neutral tech buildings, such as oil derricks and tech airports, as in Yuri's Revenge. Before, they had none. A saved random map seed builds a map with them, and its later passes differ from before. [Random map generation](/systems/map-generation/#tech-buildings) gives the rules.
