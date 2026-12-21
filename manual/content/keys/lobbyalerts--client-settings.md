---
key: LobbyAlerts
scope: client-settings
label: Lobby alerts
summary: Plays a sound, and flashes the taskbar button, when something happens in a multiplayer lobby.
see_also: [LobbyAlerts]
when_omitted:
  kind: value
  value: "On"
---

`LobbyAlerts=` in the `[Audio]` section of `RA2MD.INI` sets what the LAN room, the CnCNet room and the CnCNet lobby chat do when something happens in them. `On`, the default, plays a sound and flashes the taskbar button. `Sound Only` plays the sound and never flashes. `Off` does neither. The sounds follow the interface and sound volume.

Four events play a sound: a player joins, a player leaves, a chat message from someone else arrives, and the host starts the game. The sounds are the game's own `PlayerJoined`, `PlayerLeft`, `IncomingMessage` and `GameForming`. The stock rules set no `PlayerLeft`, so a leaving player sounds as `GameClosed` there. A mod can swap each one with [`SoundJoin`, `SoundLeave`, `SoundMessage` and `SoundStart`](/formats/mod-ini/#game-modes-and-game-options) in `[Lobby]` of its `mod.ini`, and can force the sounds for every player with `Sounds` in the same section.

The taskbar button flashes only while the game window is not in front, and stops when it comes to the front. It flashes when a player joins your room as host, when everyone in your room is ready, when a chat line names you, and when the match starts. Flashing never takes the focus or raises the window.

Some events make no alert. Opening a room that already holds players is silent, and so is anything you do yourself and anything a player you ignore does. A sound of one kind plays at most once in 500 milliseconds, so a crowd joining at once makes one sound.

The **Lobby alerts** choice in the Multiplayer group of the Audio settings page sets the key. A `LobbySounds=no` saved by Beta 37 reads as `Off` until the choice is saved again.

```ini title="RA2MD.INI"
[Audio]
LobbyAlerts=Sound Only
```
