---
title: Offer the last save, a restart and the difficulty when a mission is lost
category: feature
release: 0.2.0
targets:
- type: system
  id: campaign-progression
  effect: changed
credit: [MentalHomiega]
---

A lost mission asked only "Would you like to replay this mission?", and No went to the main menu. It now opens a Mission Failed window. Load Last Save loads the newest save of that mission and shows when it was made; it is there only when such a save exists. Restart plays the mission again. Difficulty changes the difficulty the restart is played at, and nothing about the units. Main Menu leaves. A save under a name you typed yourself is found if this run of the game wrote or read it; from an earlier run we find the autosaves, the quick save and saves that keep the mission's name.
