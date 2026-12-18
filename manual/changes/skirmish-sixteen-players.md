---
title: Let a skirmish seat up to 16 players
category: feature
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

Add Seat on the skirmish screen adds players past the map's numbered start positions, up to 16. Those players start on open ground, as far as possible from the starts already taken and near ore where there is any; a player for whom no place is left sits out, and a message names that player. `[Basic] StartWaypoints=` in a map says how many of its first waypoints are start positions, 8 unless the map sets 1 to 16. LAN games take up to 16 players; see the LAN record.
