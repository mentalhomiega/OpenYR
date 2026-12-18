---
title: Let a LAN game seat up to 16 players
category: feature
release: 0.2.0
targets:
- type: system
  id: skirmish-setup
  effect: changed
credit: [MentalHomiega]
---

A LAN game holds up to 16 houses, people and computer players in any mix. The host's lobby has Add Seat and Remove Seat, as the skirmish screen has, and the guests see a note when players start on open ground because the map has fewer numbered starts. The AI Players slider reaches as many computer players as there are seats left. A mod's `[Maximums] Players=` in the rules, which stock rules do not set, still limits the match, and the in-game chat keys F1 to F8 are unchanged. CnCNet rooms still take at most 8 players. A build before this change cannot join a LAN game of this one, and the join is refused as too old or too new.
