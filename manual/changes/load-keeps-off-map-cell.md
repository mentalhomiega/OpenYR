---
title: Keep the off-map cell across a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

Every cell outside the map shares one stand-in cell. A load gave that cell another number and cleared what lay on it, so a loaded game could choose other targets for a team and other scorch marks at the edge of the map than the running game. The whole cell is now in the save.
