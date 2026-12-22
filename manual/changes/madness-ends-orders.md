---
title: "End a berzerk object's orders with its madness"
category: fix
release: 0.2.0
targets:
- type: system
  id: warheads
  effect: changed
- type: key
  id: Psychedelic
  effect: changed
credit:
- MentalHomiega
---

When the madness of a `Psychedelic=yes` warhead ends, the object now drops its target and returns to guard, or goes hunting when a computer player owns it, as in Yuri's Revenge. Before, a player's unit kept shooting the friendly object it had picked and stayed on the hunt until it got an order.
