---
title: Open the map list quickly with many loose maps
category: fix
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

The multiplayer map list read every loose `.YRM` and `.MPR` file in full each time it opened, which could take seconds. It now reads only the sections it needs, and remembers the answer until the file changes.
