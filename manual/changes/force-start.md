---
title: Force start in the CnCNet room and the LAN lobby
category: feature
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

When every player has joined but some have not pressed Accept, the host's Go! reads Force start. Pressing it asks first, "Player_ and Other_ are not ready. Start anyway?", with Start anyway and Wait. The players not ready start with the side, colour, start and team they have now, and a chat line on their screen says the host started the match. The button stays off, with its reason in the note beside it, when a player is still joining, is on another build, lacks the map or a mod's files, shares a colour with another player, or the map holds too few seats. A guest plays a start only when it comes from the host and its own map and files are in order; if not, it tells the host why and the host cancels the match for everybody, so nobody waits in a match that is missing a player. Auto-start still waits until everyone is ready.
