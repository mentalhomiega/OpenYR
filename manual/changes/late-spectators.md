---
title: Let people watch a LAN match that is already running
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
- type: system
  id: observers
  effect: changed
- type: system
  id: players-window
  effect: changed
credit:
- MentalHomiega
---

The host of a LAN game can switch on Late Spectators in the room. Others on the network can then watch the match after it has started, from the Network games list, with a delay of three minutes. They cannot give orders, and the match does not wait for them. Up to four can watch, or more with Unlimited Spectators, which stands beside it in the room. The host sees them in the Players window and can remove one, who cannot watch that match again. A mod sets the delay with `LateSpectatorDelay` in `[Lobby]` of its `mod.ini`.
