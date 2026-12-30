---
title: Planning key works while Ctrl and Shift are held
category: fix
release: 0.2.0
targets:
- type: command
  id: PlanningMode
  effect: changed
credit: [MentalHomiega]
---

The PlanningMode key now also turns on planning mode while Ctrl, Shift or Alt is held, unless that combination has a binding of its own. Before, a player who held Ctrl and Shift for attack-moves and then pressed the planning key got no planning mode, and each click was carried out at once.
