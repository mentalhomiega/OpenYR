---
title: Offer the default lobby options after any map
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

The lobbies took their default options and the highest starting credits from the map played last, or of the battle behind the menus, so a map with multiplayer defaults of its own changed what the next lobby offered. They now always come from the rules files.
