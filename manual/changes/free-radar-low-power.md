---
title: Keep the free radar of a mission on under low power
category: fix
release: 0.2.0
targets:
- type: key
  id: FreeRadar
  effect: changed
- type: system
  id: power
  effect: changed
credit: [MentalHomiega]
---

In a mission that grants the radar without a radar structure, the radar map now stays on while the base is short of power, as in Yuri's Revenge. Before, it went dark.
