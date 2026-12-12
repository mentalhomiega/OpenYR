---
key: LobbySounds
scope: client-settings
label: Lobby sounds
summary: Plays a sound in multiplayer lobbies when a player joins or leaves, a message arrives and the game is about to start.
see_also: [LobbySounds]
when_omitted:
  kind: value
  value: "yes"
---

With `LobbySounds=yes`, the default, the LAN room, the CnCNet room and the CnCNet lobby chat play a short sound for four events: a player joins, a player leaves, a chat message from someone else arrives, and the host starts the game. Opening a room that already holds players is silent, and a message you write yourself makes no sound.

The sounds are the game's own `PlayerJoined`, `PlayerLeft`, `IncomingMessage` and `GameForming`. A mod can swap each one with [`SoundJoin`, `SoundLeave`, `SoundMessage` and `SoundStart`](/formats/mod-ini/#game-modes-and-game-options) in `[Lobby]` of its `mod.ini`, and can force this setting for every player with `Sounds` in the same section.

The **Lobby sounds** switch in the Multiplayer group of the Audio settings page sets the key.

```ini title="RA2MD.INI"
[Audio]
LobbySounds=no
```
