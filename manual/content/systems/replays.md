---
title: Replays
summary: "How matches are recorded, what the Replays list shows and deletes, and how a viewer moves through a replay."
category: interface-controls
keys:
  - RecordReplays
  - SpectatorPage
related:
  - type: system
    id: observers
  - type: command
    id: ReplayPause
  - type: command
    id: ReplayGoTo
---

A replay is a recording of a skirmish or multiplayer match. The file holds the orders of the match and no video, and the game plays the match again from them.

## Recording

Recording is off by default. The **Record** switch on the Replays screen of the main menu, the **Record replays** switch on the Game page of the settings and [`RecordReplays`](/keys/recordreplays/) are the same setting. With it on, every skirmish and every LAN or online match is recorded. Campaign missions and resumed saved games are not, and loading a save during a match ends its recording.

Each player in a match records their own file, and nobody else needs to have the setting on. The files are in the `Replays` folder of the user directory.

## The Replays screen

Replays in the main menu lists the recordings, newest first, with the map, players, date, length and result of each. Play starts the selected one. Keep protects it from being deleted to make room, and Unkeep takes the protection off. Delete asks before it removes the file.

After a match, the oldest recordings are deleted until at most 50 files and 200 MB are left. A recording that is marked with Keep or has been renamed is never deleted and does not count.

A replay plays only in the build that recorded it, with the same map and mods. A recording that the game cannot play is dimmed, and the line under the list gives the reason. When a match went out of sync, that line says when.

## Watching

The viewer sees the whole map from the start and gives no orders. In the modern interface the screen is that of a [spectator](/systems/observers/#the-modern-interface), with a table of the players and a menu that shows the match as one player sees it. Leave Replay in the options menu ends the replay.

A label at the top of the screen gives the frame reached and the number of frames recorded, and reads `paused`, `fast` or `ended` when that applies. The replay pauses on its last frame, so the map can still be looked at.

These commands work while a replay plays, with the same default keys in both control schemes:

| Command | Default key | What it does |
| --- | --- | --- |
| [`ReplayPause`](/commands/replaypause/) | Pause | Pauses and resumes |
| [`ReplayFast`](/commands/replayfast/) | Numeric keypad plus | Plays as fast as the computer can, and returns to the game speed on the next press |
| [`ReplayBackOne`](/commands/replaybackone/) | Shift with keypad minus | Goes back one minute |
| [`ReplaySkipOne`](/commands/replayskipone/) | Shift with keypad plus | Goes ahead one minute |
| [`ReplaySkipFive`](/commands/replayskipfive/) | Ctrl with keypad plus | Goes ahead five minutes |
| [`ReplayGoTo`](/commands/replaygoto/) | Ctrl+G | Asks for a time and goes to it, or cancels a skip that is running |

The modern interface also has the buttons `-1 min`, `+1 min`, `+5 min` and `Go to` beside the match clock. A narrow screen shows as many of them as fit. The classic interface has the keys only.

## The timeline

In the modern interface a timeline stands at the bottom of the screen while a recording plays. The time played is at its left end and the length of the match at its right end. A white marker shows the moment reached.

A click on the line goes to that moment, earlier or later, and so does dragging the marker. The time under the mouse shows above the line. A notch marks a moment the recording names: a player who left, or the frame on which the players' games went apart. A screen narrower than 752 pixels, measured before the interface scale, has no timeline.

To go ahead, the game plays the match without the speed limit up to the chosen moment. To go back, it returns to a state it kept in memory, about one for each minute, and plays on from there. In a large match the picture can stand still for a few frames when such a state is taken. The replay goes on playing, or stays paused, as it was before the jump.

## Watching a live match

A person who [watches a running LAN match](/systems/observers/#watching-a-running-match) has the same buttons except `-1 min`, and no timeline. They cannot go back, and can go ahead only through the part of the match that has already arrived.
