---
title: Give the move order instead of guarding an enemy object
category: fix
release: 0.2.0
targets:
- type: enum
  id: ActionType
  effect: changed
credit: [MentalHomiega]
---

Holding the guard-area keys over an object that is not allied now shows the move cursor and moves the selected units there, as in Yuri's Revenge. Before, the units were put on area guard over the enemy or neutral object. Guarding an allied object is unchanged.
