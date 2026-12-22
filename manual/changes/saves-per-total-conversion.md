---
title: Give each total conversion its own quick saves and automatic saves
category: fix
release: 0.2.0
targets:
- type: command
  id: QuickSave
  effect: changed
- type: command
  id: QuickLoad
  effect: changed
credit: [MentalHomiega]
---

Quick saves and automatic saves of Mental Omega and of Yuri's Revenge replaced each other, and quick load could load the other game's save. A total conversion now has its own files, such as `QUICKSAVE_MentalOmega.SAV`. Saves from before are kept and renamed when the game starts. The first automatic save after the program starts now replaces the oldest one instead of always the first.
