---
title: Open the mission list with a map that has no name section
category: fix
release: 0.2.0
targets:
- type: key
  id: MenuStyle
  scope: client-settings
  effect: changed
credit: [MentalHomiega]
---

The mission list opens when a mission pack holds a map without a `[Basic]` section, and the mission takes the map's file name. The game crashed on the press of Campaign.
