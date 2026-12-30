---
title: Keep the sidebar art of the side across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
- type: system
  id: sidebar
  effect: changed
credit: [MentalHomiega]
---

A game loaded as Yuri, or as a side of a mod with sidebar files of its own, showed the radar logo of another side. A side whose `Sidebar.MixFileIndex` differs from its place in the list also got another side's sidebar. A load now finds the same files as a new game.
