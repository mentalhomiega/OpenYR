---
title: Let people watch a match from the lobby
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

A person can choose Spectator in the skirmish screen, the LAN lobby and the CnCNet room. A spectator takes no start, colour or team, and the match gives them a seat that sees the whole map, owns nothing and does not decide the result. A LAN game or CnCNet room takes up to 16 people, spectators included. The host turns spectators off with `/spectators off`, and a mod does the same with `Spectators=no` in `[Lobby]` of its `mod.ini`. A match needs two sides that can fight, and the start note says so when it has one. A match with only spectators for people plays until one side is left; it no longer ends at the first defeat.
