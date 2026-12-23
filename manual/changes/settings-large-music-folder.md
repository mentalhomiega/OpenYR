---
title: Settings with a large Music folder
category: fix
release: 0.2.0
targets:
- type: system
  id: music
  effect: changed
credit: [MentalHomiega]
---

Opening the settings during a game no longer waits while the game reads every file of a large `Music` folder. Tracks whose length is not known yet are listed without it, and get it when the settings are opened again.
