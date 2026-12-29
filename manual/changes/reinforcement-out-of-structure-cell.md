---
title: Bring soldier reinforcements out of a structure on their own cell
category: fix
release: 0.2.0
targets:
- type: action
  id: TACTION_REINFORCEMENTS
  effect: changed
credit: [MentalHomiega]
---

A team of soldiers brought next to a structure that is neither a barracks nor a weapons factory now comes out of it on its waypoint's cell when that cell is free, as in Yuri's Revenge. Before, it left through the first free cell around the structure, which could be on the far side.
