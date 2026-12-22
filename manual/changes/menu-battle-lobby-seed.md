---
title: Keep the seed of a LAN match when the menu battle starts again
category: fix
release: 0.2.0
targets:
- type: key
  id: MenuBattle
  effect: changed
credit:
- MentalHomiega
---

The battle behind the menus no longer changes the random seed that the players of a LAN lobby have agreed on. A battle that started again just before the match began gave that player's game other random numbers, and the match went out of sync.
