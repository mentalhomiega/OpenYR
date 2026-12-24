---
title: Play co-op and challenge maps in a CnCNet room
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The room of the built-in CnCNet lobby can start a mod's co-op and challenge maps. It lists the computer players the map seats as locked rows, keeps the countries, colors, teams and starts the map reserves, and needs as many people as the map's `MinPlayers` before the host can start. `CoopMinPlayers=no` lifts that number, as on a LAN, and an online match still needs two people. Going back to another map returns the host's own AI players.
