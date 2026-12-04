---
title: Let garrison, battle bunker and bio reactor script members look again
category: fix
release: 0.2.0
targets:
- type: mission
  id: TMISSION_GARRISON_STRUCTURE
  effect: changed
- type: mission
  id: TMISSION_ENTER_BATTLE_BUNKER
  effect: changed
- type: mission
  id: TMISSION_ENTER_BIO_REACTOR
  effect: changed
credit: [MentalHomiega]
---

The Garrison structure, Enter battle bunker and Enter bio reactor script lines send every member to the nearest structure that has room when the line runs, as Yuri's Revenge does, even when that structure has room for fewer of them. A member that finds the structure full when it gets there looks for the next nearest one from its guard mission. Before, the team counted the members it had already sent and sent the rest straight to the next structure.

The member keeps looking whenever it is on guard, so one that leaves the structure later goes back into the nearest one with room. A human player's soldier stops looking for a Bio Reactor once it leaves one. A unit that a mind-control decision sends to a Bio Reactor looks again the same way.
