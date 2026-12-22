---
title: Settle starts on open ground the same way on every machine
category: fix
release: 0.2.0
targets:
- type: system
  id: starting-forces
  effect: changed
credit: [MentalHomiega]
---

In a LAN match of more than eight houses on a map with fewer numbered starts, the starts on open ground depended on the map each machine had loaded before, so construction vehicles could stand in different places and the match went out of sync at once. The search now reads the movement zones of the loaded map. With up to eight houses, a start on open ground now lies at least 16 cells from every other start and on ground connected to one of them, and a map without room no longer keeps the loading screen up forever: the house sits out.
