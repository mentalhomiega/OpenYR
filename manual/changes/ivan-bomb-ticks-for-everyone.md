---
title: "Let every player hear an Ivan bomb tick"
category: fix
release: 0.2.0
targets:
- type: system
  id: ivan-bombs
  effect: changed
- type: key
  id: BombTickingSound
  effect: changed
credit:
- MentalHomiega
---

An Ivan bomb now ticks for every player who can hear the place, whoever planted it, as in Yuri's Revenge. Before, only the planter heard it, so nothing told the owner of a bombed structure. A bomb on an object that is off the map, such as a passenger, is silent.
