---
title: Computer teams gather at the base of their own enemy
category: fix
release: 0.2.0
targets:
- type: mission
  id: TMISSION_GATHER_AT_ENEMY
  effect: changed
- type: mission
  id: TMISSION_GATHER_AT_BASE
  effect: changed
credit: [MentalHomiega]
---

A computer team that gathers before an attack now goes to the edge of the base of its house's main enemy, as in the original game. The enemy was looked up as a country and not as a player, so in a skirmish, or in a mission with a house list of its own such as Yuri's Revenge Allied 5, a team could skip the gathering step or gather at the base of another player. The Phobos script lines that look for targets of the main enemy only had the same fault.
