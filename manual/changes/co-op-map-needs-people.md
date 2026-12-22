---
title: Stop a LAN host from starting a co-op map with too few people
category: fix
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

A co-op map of a mod's map list needs as many people as its `MinPlayers` before the host of a LAN game can start it, and the lobby says how many. Before, one person could start Mental Omega's co-op maps, some of which cannot be won with the second seat empty. A mod can turn the rule off with `CoopMinPlayers=no`. The skirmish lobby shows the number and starts as before.

The room of the built-in CnCNet lobby no longer starts a co-op or challenge map, because it does not seat the map's computer players.
