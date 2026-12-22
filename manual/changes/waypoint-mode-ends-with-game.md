---
title: End waypoint, beacon and attack-move mode with the game
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A waypoint that was still picked up when a mission ended or was restarted left the next one in waypoint mode with a hidden pointer, and moving the mouse wrote into freed memory. Beacon placement and an armed attack-move order carried over as well. A new or loaded game now starts without any of them.
