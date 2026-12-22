---
title: Keep Select By Veterancy safe after units are lost
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

`VeterancyNav` (Y) and `HealthNav` now skip units that have been destroyed, have left the map or no longer belong to the player. Before, a unit destroyed during a cycle could stop the game when the cycle reached its rank.
