---
title: Let people watch a LAN match that is already running
category: feature
release: 0.2.0
targets:
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The host of a LAN game can switch on Late Spectators in the room. Others on the network can then watch the match after it has started, from the Network games list, with a delay of three minutes. They cannot give orders, and the match does not wait for them. A mod sets the delay with `LateSpectatorDelay` in `[Lobby]` of its `mod.ini`.
