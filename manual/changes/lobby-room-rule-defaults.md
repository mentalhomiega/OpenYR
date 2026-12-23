---
title: Start LAN and online rooms from the same rules defaults as skirmish
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

A hosted LAN or online room now starts with the game speed, Short Game, Re-Deployable MCV, Fog Of War and Multi Engineer that `[MultiplayerDialogSettings]` gives, as the skirmish lobby does and as Yuri's Revenge does. With the stock rules this turns Short Game and Re-Deployable MCV on and moves the game speed from 6 to 5. Before, a room started with these off and at the fastest speed.
