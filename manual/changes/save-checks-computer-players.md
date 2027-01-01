---
title: Check a save's start limit
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A damaged save could give the map more start waypoints than the game has room for, and the game could crash on it. The number is now held to its range as the save loads.
