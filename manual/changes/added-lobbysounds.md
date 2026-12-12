---
title: Add LobbySounds to play sounds in multiplayer lobbies
category: feature
release: 0.2.0
targets:
- type: key
  id: LobbySounds
  effect: added
credit:
- MentalHomiega
---

[`LobbySounds`](/keys/lobbysounds/) plays a sound in the LAN room, the CnCNet room and the CnCNet lobby chat when a player joins or leaves, a message from someone else arrives and the host starts the game. It is on by default, with a **Lobby sounds** switch on the Audio settings page. A mod's `mod.ini` can force it with `Sounds=` and swap each sound with `SoundJoin`, `SoundLeave`, `SoundMessage` and `SoundStart` in `[Lobby]`.
