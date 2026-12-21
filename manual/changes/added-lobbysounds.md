---
title: Add LobbyAlerts to alert the player in multiplayer lobbies
category: feature
release: 0.2.0
targets:
- type: key
  id: LobbyAlerts
  effect: added
credit:
- MentalHomiega
---

[`LobbyAlerts`](/keys/lobbyalerts/) plays a sound in the LAN room, the CnCNet room and the CnCNet lobby chat when a player joins or leaves, a message from someone else arrives and the host starts the game. With `On`, the default, the taskbar button also flashes while the game window is behind another window: when a player joins the host's room, when everyone is ready, when a message names the player and when the match starts. `Sound Only` plays the sounds without flashing and `Off` does neither. The **Lobby alerts** choice is on the Audio settings page. A mod's `mod.ini` can force the sounds with `Sounds=` and swap each sound with `SoundJoin`, `SoundLeave`, `SoundMessage` and `SoundStart` in `[Lobby]`.
