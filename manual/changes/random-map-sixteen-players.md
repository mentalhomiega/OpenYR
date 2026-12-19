---
title: Random maps for up to 16 players
category: feature
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

The random map screen offers 2 to 16 players. A map for 9 to 16 players is larger, giving each player the room an 8-player map gives (191 to 247 cells a side at 16 players), and writes `[Basic] StartWaypoints=` with its player count. Each start is level ground that takes a construction yard, lies in the land the other starts reach, and has ore laid at it. If the map has no room for its starts, generation stops with a message. A seed for 2 to 8 players builds the map it built before.
