---
title: Load games whose players use the added colors after a restart
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A saved game with a player in one of the colors past the first eight, as in most games with more than eight players, loads in a newly started game with that player's color. Before, the game could crash on the first frame after the load. A save of an earlier beta holds only the shade shown on the radar, so its added colors can look slightly different.
