---
title: Keep superweapons in a mission loaded after a skirmish
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

A campaign save loaded after a skirmish or multiplayer match took over the options of that match. With superweapons turned off in the lobby, the superweapons of the loaded mission were gone, and building beside allied structures followed the lobby too. A mission now always has its own options, whether it is started or loaded.
