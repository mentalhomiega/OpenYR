---
title: Keep the game running when a soldier leaves a tunnel into a full cell
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

A soldier who came to the end of a map's tunnel while the cell there was full of soldiers who could not get away stopped the game for good. The game now goes on, and the soldier waits in the tunnel until there is room.
