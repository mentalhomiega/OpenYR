---
title: Show the live battlefield behind the menus of a multiplayer match
category: feature
release: 0.2.0
targets:
- type: key
  id: LiveMenuBackground
  effect: added
credit: [MentalHomiega]
---

The battlefield now keeps moving behind an open menu in a multiplayer match. Before, the picture froze when the menu opened and jumped to the current state of the match when it closed. `LiveMenuBackground=no` under `[Options]` in `RA2MD.INI` holds the picture still.
