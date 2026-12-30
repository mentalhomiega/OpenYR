---
title: Planning mode works with every key bound to it
category: fix
release: 0.2.0
targets:
- type: command
  id: PlanningMode
  effect: changed
credit: [MentalHomiega]
---

Planning mode now stays on while any key bound to the PlanningMode command is held. Before, with two keys bound to it, only one of them worked. Holding the other one ended the mode at once, so each waypoint click was an ordinary order that replaced the order the units were carrying out.
