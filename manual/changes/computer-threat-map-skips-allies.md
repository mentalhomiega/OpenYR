---
title: Leave allies out of a computer house's threat map
category: fix
release: 0.2.0
targets:
- type: system
  id: base-attacked
  effect: changed
- type: mission
  id: TMISSION_ATTACK_BUILDING_WITH_PROPERTY
  effect: changed
credit: [MentalHomiega]
---

Units and structures of its allies no longer count as a threat to a computer house, as in Yuri's Revenge. A team whose script tells it to attack the building with the least threat no longer passes over a building that its allies hold, and teams that avoid threats no longer walk around their own side.
