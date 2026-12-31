# Replays

A replay is a recording of a skirmish or a multiplayer match that the game plays back to the same result. It stores the events the match executed and no video, so the file is small, and the game plays the match again from those events. During playback the game compares hashes of its state with the hashes in the file to check that the result is the same.

A replay plays only in the build that recorded it, with the same map and mods. The Replays list dims a recording the game cannot play and says why.

## What is recorded

Recording is off by default. `RecordReplays=yes` under `[Options]` in `RA2MD.INI` records every skirmish and every multiplayer match: LAN games, matches of the built-in online room, and matches a launch file (`-SPAWN`) starts, which is how the CnCNet client starts them. The Record replays switch on the Game tab of the options and the Record switch on the Replays list set the same key. A campaign mission and a resumed save are not recorded, and a save loaded during a match ends the recording at the last frame before it. The file is written to `Replays\<map>-<date>-<time>.rep` in the user directory.

Every machine in a match can record it, a spectator's too, and each writes its own file. The recording only reads the game: it draws no random number and sends nothing, so players with and without it can play together. A thread of its own writes the file, so the game loop never waits on the disk. No other program can open the file until the match has ended, because it names what every player does.

| Part of the match | In the recording |
| --- | --- |
| Orders of every player: production, placement, moves, attacks, super weapons, planning, selling, repairing | Yes, on the frame they ran, in the order they ran |
| Alliances, beacons and their text, a change of the game speed, surrendering | Yes, as the events they are |
| A player who left or lost the connection, and the computer that took the house over | Yes, as the event on which every machine removes the player |
| The seats: names, countries, colors, teams, spectators, computer players | Yes, as launch file text and as the houses the match started with |
| The map | The file itself when it is not in an archive of the game or in a mod's folder; else its name and checksum |
| Network timing (send period, look-ahead, frame rate) | The values, on the frame they took effect. The look-ahead sets how long a beaten house lasts, and the frame rate paces the playback |
| Frame reports, timing events, network reports, latency settings | No. They steer the network and not the match |
| Opening the options menu, a request to save | No. They change nothing in the match |
| Chat | No. It is not part of the match and can be private |
| Addresses, ports and the tunnel | No |

For a match against other machines, and for a match the menus started, `Spawner_Describe_Session` in `code/spawner.cpp` and `SpawnerConfigClass::Write_INI` write the match as launch file text: the map and its title, the match options and the mode, the people's seats, and each computer's country, color, difficulty, start position and alliances. The text of a skirmish's launch file is stored as it was read. Playback starts the text through the launch file path. A computer's free color is not part of the launch file format, so it plays back in the stock color of its seat; colors do not affect the simulation.

An autotest script can name the file with `recordreplay <name>`, which also turns recording on.

### Room

When a match ends, the oldest recordings are deleted until at most 50 files and 200 MB are left (`ReplayList::Prune` in `code/replaylist.cpp`). A file is deleted only when it still has the name the recording gave it. A renamed file, a file marked with Keep in the Replays list and a file this build cannot read are never deleted and do not count.

## The Replays list

The main menu has a Replays entry in both menu styles. It lists the `.rep` files in the `Replays` folder, newest first, with each one's map, players, date, length and result. A file that is not a replay, or is of another revision, is listed by its file name with the reason. The code is in `code/ui/screens/replays` and `code/replaylist.cpp`.

Play starts the selected recording through the launch file path. Keep marks it so that it is not deleted to make room, and Unkeep takes the mark off. Delete asks first and then removes the file. A recording this game cannot play is dimmed, and its reason shows under the list and in a message when Play is pressed. For a match that went out of sync the line under the list says when. The list judges the build, the map file and the mods. The rules, art and AI checksums can be judged only after the match loads; a difference there shows the same message, and the game returns to the menu.

A replay started from the list returns to the main menu when it ends or is left. The menus' own settings, such as the player's name and color, the lobby options and the random seed, are put back by `Spawner_Release`.

## Watching a replay

A person who watches a replay sees the whole map and, in the modern interface style, has the interface of a spectator: the table of the players, the match clock and the menu of whose view to see ([INGAME_UI.md](INGAME_UI.md#spectator-view)).

During playback the orders the player gives have no effect, as [Playback](#playback) describes. The view, the selection and the menus still respond, and the options menu's Leave Replay ends the playback. Saving, loading and surrendering are not offered. A click on the map selects and inspects but gives no order, the order commands (stop, guard, deploy, scatter, cheer, repair, sell, planning, waypoints, attack-move, quick save and load) do nothing, and the sidebar's orders are discarded with the other events.

A label at the top of the view, right of the clock in the modern interface style, shows the frame played of the frames recorded, and `paused`, `fast` or `ended`. At the last recorded frame the playback pauses, so that the map can still be looked at. These commands control the playback. They are in the keyboard bindings, so a player can rebind them:

| Command | Default key | Effect |
| --- | --- | --- |
| `ReplayPause` | Pause | Stops the frames; the view and the menus keep working |
| `ReplayFast` | Numeric keypad plus | Plays without the frame limit of the game speed; a second press returns to the game speed |
| `ReplayBackOne` | Shift and numeric keypad minus | Goes back 1 minute of the match |
| `ReplaySkipOne` | Shift and numeric keypad plus | Skips 1 minute of the match |
| `ReplaySkipFive` | Ctrl and numeric keypad plus | Skips 5 minutes of the match |
| `ReplayGoTo` | Ctrl+G | Asks for a time of the match and goes to it; cancels a skip that runs |

Keyboard files saved before version 6 gain the first two keys, files before version 9 the keys that skip ahead, and files before version 10 `ReplayBackOne`, when they name no other command on them.

### Skipping ahead

In the modern interface style the buttons `-1 min`, `+1 min`, `+5 min` and `Go to` stand left of the match clock and do what the keys do. A frame too narrow for all of them shows the ones nearest the clock, `Go to` last to go: at 640x480 none fits, and the keys remain. The classic interface style has the keys.

`Go to` opens a small box that says where the replay is and where it ends, and takes a time as minutes (`12`), minutes and seconds (`12:30`) or hours, minutes and seconds (`1:02:05`). The match stands still while the box is open. A time that has passed [goes back](#going-back). A time past the end goes to the end.

A skip runs every frame up to its target, so each recorded hash on the way is compared as in a playback without skips. It uses the path on which a late spectator catches up: no frame limit, ten pictures a second and no sounds. It ends before the target frame runs, and the replay then goes on playing or stays paused, as it was before. Meanwhile:

- The label reads `Skip to 12:00 - 34%`, the target and how much of the way is done, and the clock beside it shows the time reached. The classic interface style has no clock, so there it reads `Skipping 4:12 to 12:00 - 34%`.
- `Go to` reads `Cancel`. It stops the skip at the frame reached, and the replay goes on as before the skip. `ReplayPause` stops it there and leaves the replay paused.
- `+1 min` and `+5 min` add to the target.
- The menus open and Leave Replay works. The skip stands still while a menu is open.

The match clock shows the time of the frame at the game speed or the network frame rate the recording holds, whatever the speed of the playback. `MatchTimeClass` in `code/matchtime.h` turns frames into times and back. The debug log gets a `REPLAY skip from frame` line for each press and one with the frame, the number of frames and the time it took when the skip ends.

A late spectator of a live match has the same buttons but `-1 min`, and cannot go back. A skip goes at most to 4 seconds before the end of what has arrived, which is what a spectator who caught up has in hand. The host sends nothing before its delay has passed, so a skip shows nothing early.

How long a skip takes depends on how much is on the map. We measured it at 1920x1080 on one PC (26 December 2026):

| Match | Skipped | Took | Match minutes in a minute |
| --- | --- | --- | --- |
| One person and three computer players, the first 4.4 minutes | 11,899 frames | 1.6 s | 160 |
| Eight computer players on XMP22S8, 26 minutes | 70,099 frames | 38 s | 40 |

In the second match 5 minutes took 3.5 seconds at the start and 7.7 seconds from minute 5 on. The match itself (`Logic.AI`) is 77% of that time, the ten pictures a second about 8%, and the comparison of the hashes does not show. The interface's documents are brought up to date only in the passes that draw. Before that they took another 15%.

`tests/replay/playback-skip.txt`, `playback-skip-paused.txt` and `playback-skip-leave.txt` prove the skips, `playback-long-skip.txt` measures them, `net-playback-skip.txt` skips in the recording of a network match and `net-late-skip.txt` as a late spectator. `tests/autotest/replay-skip-absent.txt` checks that a match has none of it, and `tests/matchtime` pins the times.

### Going back

A recording goes back to any moment: with `-1 min` and its key, with a time in the `Go to` box, or on the timeline. No frame runs backward. While a recording plays, the game keeps the state of the match in memory at intervals, returns to the last state before the target and skips from there. The replay then goes on playing or stays paused, as it was. The view, the zoom and the player whose view is shown stay. After the end of the recording `-1 min` and the timeline still work, and the replay goes on playing from there.

The timeline is the bar at the bottom of the frame in the modern interface style. The time played stands at its left end and the length of the match at its right end. The white marker is the moment played, the thick line behind it the part played, and the thin line runs as far as the match has run so far. During a skip a hollow marker shows where it goes. A notch above the line is a moment the recording names: a person who left, or the frame the players' games went apart. A click goes to that moment, and a drag goes to where the marker is let go. The time under the mouse, and the text of a notch, show above the bar. The bar keeps the same distance to both sides, so that it clears the card of the selection, and is up to 1200 frame pixels wide at a HUD size of 100. A frame less than 752 wide has none. The classic interface style has the keys only.

| Part | Where |
| --- | --- |
| The snapshots: which are kept, their memory and the thread that packs them | `code/replaysnaps.h` |
| Taking a snapshot, going back to one, and starting the match again: `Serve_Snapshots`, `Make_Jump` | `code/replay.cpp` |
| The state itself: `Collect_Save` and `Restore_Save_File`, the code of a saved game, without a file | `code/saveload.cpp` |
| The timeline: `Watch_Timeline_Track`, `Watch_Timeline_Grab`, `Watch_Timeline_Drop` | `code/watchhud.*`, `ui/hudwatch.*` |

- **When.** One at frame 0 and then one every 2,700 frames, a minute at 45 frames a second, or a fortieth of a recording of more than 108,000 frames. They are taken at the end of a frame and used between two frames, at the start of a pass of the main loop. Playing the same frames again takes no second one. Only a recording that plays has them, not a match, a late spectator or a menu.
- **What is kept beside the state.** A saved game does not hold the place in the recording's events and hashes, the network timing, the game speed, the counts of the spectator's table and the beacons. `Collect_Beside` and `Put_Back_Beside` hold them. The order in which the objects were made and the subzones the path search uses are in the saved game: of two targets worth the same a unit takes the first in the order, objects that lose a target draw random numbers in that order, and two paths of the same cost differ by the numbers of the subzones, so a match without them could go another way after a load.
- **Memory.** A state is 9 to 32 MB and packs to 0.7 to 3.1 MB. When the packed ones take more than 256 MB, every second one goes and the next ones come twice as far apart. They are in memory only and never in the list of saved games.
- **Checks.** After going back the state hash has to be that of the snapshot. Each recorded hash on the way is compared again but counted once, since the counts go back with the match. If a frame differs that did not differ in a run from the start, the snapshots are dropped, the match starts again from frame 0 and runs to the moment asked for. The same happens when no snapshot can be used. The debug log has a `REPLAY snapshot`, a `REPLAY jump` and, for this, a `REPLAY frame ... differs after a jump back` line.
- **How it is taken.** Once a frame has run, the match stands still until the next one, and the game only waits and draws. `Replay_Begin_Snapshot` divides the state into parts then, and `Sync_Delay` has them collected in slices of 3 ms between the draws, by up to five threads. A part that has begun is finished, so a slice can last some milliseconds longer. The frame with a snapshot lasts at least twice the time the last snapshot took, so the slices and the draws fit in, and moving objects are drawn along their move over that longer time. `Replay_Finish_Snapshot` takes what is left before the next frame. Joining, packing and all else happens on another thread. During a skip, without a frame limit and at frame 0 the state is collected at once. A jump leaves nothing selected, because the watcher can click between two slices.

How long the game does nothing else for a snapshot, in milliseconds. Measured on one PC that was busy with other programs, at 1920x1080 and 45 frames a second, with eight computer players on `XMP22S8.MAP`, at frames 10,800 and 18,900 in two runs each:

| Match | State, packed | In one pass, as in Beta 37 | In parts, all at once | In slices, the longest one | Go back to a snapshot |
| --- | --- | --- | --- | --- | --- |
| Yuri's Revenge | 16 MB, 1.8 MB | 24 to 51 | 11 to 21 | 6 to 13 | 0.4 to 0.7 s |
| Mental Omega | 32 MB, 3.1 MB | 42 to 78 | 19 to 23 | 5 to 18 | 1.0 to 1.3 s |

There were four to nine slices, and the one frame lasted up to 45 ms in place of 22.

The frames from the snapshot to the moment asked for come on top: up to a minute of the match, 1.3 seconds in a 25-minute one.

A match that is won or lost ends the game with the score screen. In a recording the last frame comes first: the replay pauses there, so that it can still go back, and the score screen follows when it is resumed.

`tests/replay/playback-back.txt`, `playback-back-paused.txt` and `net-playback-back.txt` go back in every way above, `playback-long-back.txt` and `playback-back-mo.txt` in long matches, `playback-long-sweep.txt` uses every snapshot of one, `playback-snapshot-slices.txt` does so with snapshots collected in slices, `playback-timeline-pictures.txt` shows the bar, `playback-back-radar.txt` checks that the radar stays open, and `tests/replaysnaps` pins which snapshots are kept. `tests/autotest/replay-skip-absent.txt` checks that a match takes none.

## Playback

`-REPLAY=<file>` plays a replay, looked up in the `Replays` folder when the path names no folder. An autotest script does the same with `playreplay <name>`. Both start the match from the launch file text in the replay, not from `SPAWN.INI`.

A replay of a network match plays on one machine and opens no network. `Session.Type` is still the type of the recorded match, because rules of the match depend on it, and `SessionClass::Has_Peers()` says whether there are other machines to talk to. The person watches as the house that made the recording.

The game refuses the replay, writes a `REPLAY refused:` line to the debug log and ends, when the build (version, commit and platform), the map file, the rules, art or AI checksums, the mods, the random seed or the player's house differ from the recording. Run with the same `-MOD=` switches as the recording. A map the file holds is read from the file in place of any map of that name on the machine, and is not written to the disk.

Anybody can have written a replay, so it opens no file outside the game's folders: the game's own, the user directory, the mods' and the searched ones. A replay is refused when its map or the `Scenario=` of its launch text is on another machine, on a drive or in a folder outside those, or names a Windows device. The launch text's `CustomLoadScreen=` is not read. The names in the map that the file holds, such as a unit's image, find no file outside those folders either (`CDFileClass::Keep_In_Game_Folders`).

Each frame, `Replay_Run_Frame` in `code/replay.cpp` takes the place of the order queue. It lets the watcher's options menu and leaving through, discards every other order the player and the autotest script queued, and executes the recorded events of that frame in the order they ran. Nothing else is replaced: the view, the selection and the menus still respond, and a script step that changes the simulation without an event (the `strike`, `move` and `attack` steps in a skirmish) changes the match.

Each recorded hash is compared on its frame. The debug log gets `REPLAY mismatch frame N:` for the first three differences and one `REPLAY result:` line at the end, which says `MATCH` or `MISMATCH` with the number of frames, events and hashes checked and the first frame that differed. A recording without a closing record ends at its last record. An unattended run exits with 0 on a match, 1 on a mismatch and 2 when the replay is refused. In any other run the watcher can resume after the last recorded frame, and the match then goes on with no events.

## Late spectators

A match in the LAN lobby can be watched by people who come after it has started. The host switches Late Spectators on in the room; it is off each time a room opens, and guests see it. In the Network games list of another machine the running game then has a Watch button in place of Join; a running game that is not offered to spectators reads Running, and the button is off. The spectator sees the match with a delay, three minutes unless a mod sets `LateSpectatorDelay` in `[Lobby]` of its `mod.ini`, so that watching tells a player's friends nothing they can use. Unlimited, beside it, lifts the limit of four. It works only while Late Spectators is on, and is off each time a room opens too.

The host's game serves the recording of the match as it is made, whether or not `RecordReplays` writes it to a file, and the spectator's game plays it as a replay that is still growing. The spectator takes no part in the match: the players' machines wait for nothing from late spectators and take no orders from them. What [Watching a replay](#watching-a-replay) says holds for them too.

| Part | Where |
| --- | --- |
| The bytes: `WriterClass` hands its header and then blocks of whole records to a listener, and `Parse_Live_Header` and `Append_Live` make a growing replay of them | `code/replayfile.*` |
| The server and the client, with every limit below. Neither knows the engine | `code/watchstream.*` |
| Who serves, who may watch, and what the player is told | `code/watchlive.*` |
| How playback keeps up: `Replay_Serve_Playback` | `code/replay.cpp` |

The transfer runs over TCP on the port number the game's UDP socket has, on a thread of its own at each end. The game thread only copies a block of records into memory twice a second. Each message is a type byte, a 32-bit length and that many bytes:

| Message | From | Content | Limit |
| --- | --- | --- | --- |
| Hello | Spectator | Protocol revision, build, mods, the spectator's name. The only thing a spectator ever sends | 4 KB |
| Answer | Host | Welcome or the reason not, the seconds to wait, the host's build and mods | 4 KB |
| Header | Host | The length of the replay file up to its first record, with the map when it does not come with the game. The length may be up to 20 MB | 4 bytes |
| Part | Host | The next bytes of that header, until all are there | 64 KB |
| Records | Host | Whole records, about 30 frames of them | 1 MB |
| Decided | Host | The match is decided: what follows was still held back | 0 |
| Keep-alive | Host | Sent when nothing else was for 5 seconds | 0 |
| End | Host | Whether the recording was sent to its end, stopped before it, or the host removed the spectator | 1 byte |

- **Delay.** The host holds every byte back by the clock, the header too, so a changed client gains nothing. When the match is decided the rest goes out at once. It counts as decided when one side of people is left, or none after a defeat by the computer, the match is in sync and nobody was lost through a broken connection, because a host who was cut off also ends up alone while the others play on. When only the host leaves, the rest still goes out after the delay for as long as the host's game runs, and closing that game ends it. Guests see the host's delay in the room: it comes with the host's choice.
- **The same game.** The host refuses another build or other mods before it sends anything. The map, the rules, art and AI checksums and the random seed are checked as a replay's are.
- **Falling behind.** A spectator more than 10 seconds behind what has arrived plays without the frame limit until 4 seconds are left, draws ten frames a second meanwhile and leaves the sounds out. One with nothing left to play waits until 2 seconds of the match are there. What was held back when the match was decided is watched at its own speed, also by a spectator who was still waiting for the delay then.
- **Removing a spectator.** The host's Players window lists the spectators with name and address, and Remove ends one's view for the rest of the match. The spectator's game says why. The address is then refused until the next match, whatever name, build or mods the Hello gives. That stops a person on the same machine and network. It does not stop somebody who takes another address, such as from a second machine, and it keeps out everybody who shares the address; others who already watch from there stay until they are removed too. Removing gives no order and draws no random number, so the players' machines take no notice.
- **Names.** Anybody can write a Hello, so a name proves nothing, and the address beside it tells two of the same name apart. The host cuts it to 63 bytes and keeps only the letters of Latin, Greek, Cyrillic, Chinese, Japanese and Korean and printable signs, so none can turn the text around or stay invisible (`Clean_Name`). The window shows it as plain text.
- **Limits on the host.** At most 4 spectators, or 1000 with Unlimited on, of whom at most 4 come from one address. At most 4 connections that have not said Hello, 2 of them from one address; others are closed. The port closes when the recording has been sent. A connection has 5 seconds for its Hello, is closed for anything it sends after it, and is dropped when it takes no bytes for 30 seconds. All spectators together get at most 1 MB a second. Each spectator past the fourth adds 128 KB to that, up to 4 MB. Each round shares what is left evenly, so those who are up to date get the few KB a second they need and those who load the match get the rest. A recording of more than 64 MB stops being served, and the match goes on.
- **The ceiling of 1000.** With that many, 4 MB a second leaves 4 KB a second for each, which we estimate, but have not measured, to be about what a large match of many people needs. The most we have tested is a hundred at once on one machine. The number of sockets sets no lower one: the server waits on one at a time, and off Windows with `poll`, so `FD_SETSIZE` plays no part. A connection holds at most the message on its way out, and the recording is in memory once for all of them. A hundred who join at once load a match of 2 MB in about a minute. The host's upload has to carry it: 4 MB a second is a third of a 100 Mbit/s network.
- **Limits on the spectator.** A message that is out of order or over its limit ends the connection before its content is read. At most 96 MB are taken, with at most 1,000,000 events and 20,000 of them on one frame. The header has to be that of a network match, since the orders of a skirmish are not checked for whose units they move. The records go through the reader of a replay file and the events through the checks that events from the network go through. What [Playback](#playback) says of the files a replay names holds too.

A stopped or broken connection ends the view at the last frame that can run, and a message says why. The label at the top reads Watching, with `waiting` or `catching up` when that holds.

`scripts/run_netsync.ps1 -Watchers 2` starts copies that watch side A late and compares their check values with side A's on every frame. `-WatchFault Stop` and `-WatchFault Freeze` stop or freeze the last of them. `tests/netsync/watch-remove-side-a.txt` removes one. In scripts, `latespectators <seconds>` serves the next network match and `watchlive <address> <port>` watches one. `tests/autotest/lan-late-host.txt` and `lan-late-watch.txt` do the same through the LAN lobby. `tests/watchstream` is a contract test of the transfer with silent, flooding, hung and lying peers, removed spectators and a hundred at once.

A match that is taken back to a save, such as a timed save after the players fell out of sync, ends its recording there. Spectators see it up to that point, and the match cannot be watched from then on.

### In the CnCNet lobby

The host of a CnCNet room has the same Late Spectators switch, without Unlimited. While the match runs, the game stays in the lobby's list, and its Join button reads Watch. A spectator types the room's password, as a player does. The delay, the limit of four and what the spectator sees are those of a LAN match.

The players' machines cannot be reached from outside, so the stream goes through the tunnel of the match:

| Part | Where |
| --- | --- |
| The messages over the chat network, and the mark on a room that can be watched | `code/cncnet/watchrequest.*` |
| The way through the tunnel, at the host's and the spectator's end | `code/cncnet/watchrelay.*` |
| A stream of bytes over datagrams that may be lost, doubled or reordered | `code/cncnet/relaylink.*` |
| Deflating the stream piece by piece | `code/cncnet/streampack.*` |
| The host's side in the room, and the spectator's | `uicncnetroomdlg.cpp`, `uicncnetwatch.cpp` |

1. **In the list.** A room is normally announced as closed when its match starts. With the switch on, the host goes on announcing it, as a locked game with the same fields as before. Other CnCNet clients and older versions of OpenYR show a locked game that nobody can join. The game list has no field for more, so the room's channel tells our versions that a match can be watched: its name ends in ten digits instead of seven, of which the last three follow from the others (`CnCNet_Watch_Room_Digits`).
2. **The request.** The spectator's lobby sends the host a private message with the room's channel, a number for the tunnel, a number drawn for this request and a proof that the sender knows the password. The proof is a SHA-1 over these, the sender's name and the password, so it works for no other person or request, and the password itself is not sent. It is no secret from everybody: whoever reads the message, which is the host and the operators of the chat server, can try passwords against the proof on a machine of their own, and a short or common one is found quickly. The chat server knows the password anyway, since it is the key of the room's channel. Somebody who sets up a room of their own can collect such proofs from people who press Watch in it, which the way to join a room does not allow, so a password used elsewhere should not be typed there. Nothing in the request comes from the host, so the host cannot tell a request that was sent before from a new one. That lets nobody in who does not know the password: the key of the link follows from the password, and the answer goes to the name in the proof.
3. **The answer.** The host's lobby runs on while its match does, in another process. It answers with the tunnel's address and its own number there, or with the reason not: a wrong password, no room, a spectator the host removed, or a player of the match. It answers one request in three seconds, and one with a wrong password in six, so that nobody can fill its queue of messages. A spectator asks again every 6 seconds and gives up after 20. The spectator's lobby takes only a tunnel that is on the CnCNet tunnel list, as a guest's does.
4. **The stream.** The match serves its recording on a port of the host's machine that only that machine can reach (`LateSpectatorPort` in `SPAWN.INI`). The host's lobby carries each connection through the tunnel to the spectator's lobby, which offers it to a second copy of the game (`-WATCH=<port>,<name>`). To both games it is a connection as on a LAN, with the same checks.

Every datagram has the tunnel's envelope and then:

| Bytes | Content |
| --- | --- |
| 2 | `OW` |
| 1 | Revision, 1 |
| 1 | Data or an acknowledgement |
| 8 | The key of this spectator, which both sides work out from the request and the password. It is never sent over the chat network. A datagram without it is dropped. The stream is not encrypted, so the tunnel's operator can read it and the key |
| rest | Data: the number of the segment, whether it is the last, and up to 960 bytes. An acknowledgement: the next segment expected, the room left, and which later ones are here |

- **Rates.** All spectators of a match together get at most 64 KB a second from the host, whatever their number, and a link sends less when datagrams get lost. The stream is deflated first. A datagram has at most 985 bytes with the envelope; the tunnel takes 1024.
- **The match goes first.** Its own datagrams use another socket, thread and tunnel number, and wait for nothing here.
- **Silence.** A side that hears nothing for 20 seconds gives up. Each side sends something at least every 5 seconds, so the tunnel keeps the number.
- **Places.** The four places go by the name on the chat network, without regard to upper and lower case, and somebody who asks again under the same name takes their old place. The host's lobby puts that name into the spectator's Hello, whatever the spectator's game says, so the Players window shows who was let in. Somebody whom the match does not serve, because they never say Hello, have another version or were removed, loses the place after 10 seconds.
- **The end.** A match that was decided hands the rest to the host's lobby before its process closes, in at most 5 seconds, and the lobby goes on sending while the room is open. When the host leaves before that, the view ends with what has arrived.
- **Removing.** Remove in the Players window works as on a LAN. All connections come from the host's own machine, so the name is refused in place of the address, and somebody who comes back under another name is not recognized. The window shows no address.

`tests/watchrelay` tests the stream with lost, doubled and reordered datagrams and with nonsense, the messages, and the whole way with a tunnel of its own on this machine. `tests/autotest/cncnet-late-*.txt` plays and watches a match with the local stand-ins; the header of the host's script shows how. None of this has run against the real CnCNet servers yet: how many clients and how much data a public tunnel allows, and how other clients show the game that stays in the list, are open.

## Out-of-sync matches

A match that goes out of sync leaves a recording on each machine that recorded it. The file notes the frame the machines found the difference on and which houses differed, and it plays up to where that machine stopped. An out-of-sync report takes the recording along as its last file, so it is the one left out when the report would be larger than the 4 MB limit.

The machines ran the same events, and each file has the state hashes of its own machine. To find which machine went another way:

1. Compare two files without the game: `python -I scripts/replay_compare.py one.rep other.rep`. It names the first event and the first state hash that differ. An event that differs means the machines did not run the same orders, which is a fault of the network code. A hash that differs under equal events means that the simulation differs. The last frame that agrees is at most 30 frames earlier.
2. Play each file back in the build that made them: `-REPLAY=<file>`, or the `playreplay` step for an unattended run. The file that ends with `REPLAY result: MATCH` is from a machine that did what the build does. The file with `REPLAY mismatch frame N` is from the machine whose game changed between the hash before frame N and frame N. When both match although their hashes differ, the machines' games depended on something they do not share, such as which house is the local player's: playback takes the seat of the player who recorded the file. When neither matches, playback itself differs from a match.
3. Play the file that matches up to frame N and look at the match there, or run it with `-SYNCLOG` and compare that log with the players' debug logs.

`replay_compare.py` with one file describes it: the match, the seats, the length and the counts. `--launch` prints the launch text and `--map-to` writes out the map.

## The file

`code/replayfile.h` owns the layout. The file holds, in order:

| Part | Content |
| --- | --- |
| Magic and revision | `OYRREPLY` and the format revision, 3 |
| Mark | One byte: 1 when the player marked the recording to keep |
| Build | Packed version, commit, whether the tree had uncommitted changes, architecture |
| Data | Map file name and checksum, checksums of the rules, art and AI files in force, the mod signature |
| Match | Random seed, game speed setting, frames between hashes, the house the player controlled |
| Launch file | The launch file text that starts the match again. `GameMode=0` stands for a match without a mode, which the lobbies set up for Battle and which reads no rules file of a mode |
| List | The map's title, the time the recording started, and for each seat its name, whether it is a computer or a spectator, its house, country and color, and its allies |
| Kind | Skirmish, LAN or online |
| Name | The name the recording gave the file |
| Map | The length of the map file, and the file deflated; a length of 0 when it comes with the game or a mod |
| Records | `E` for each executed event, `H` for each state hash, `T` for each change of the network timing, `X` for the frame the match was found out of sync on, and a closing `Z` |

Numbers of the header are little-endian. A record is its tag, the frames since the record before it, and its fields; frames, lengths and houses take one byte for each seven bits, so an event of a few bytes takes a few bytes. An event record holds the event's type, its own frame, the house that issued it and its payload. The payload is the event's wire form, `EventClass::EventLength` bytes of `Data`, or the text of a beacon message. A hash record holds two 32-bit words from `Compute_Sim_State_Hash` in `code/statehash.h`: one over the position, facing, strength, mission, limbo state and owner of every object, each house's credits and the random-number state, and one over every object's target. Neither covers selection or other view state.

A hash is recorded every 30 frames. The closing record names the last whole frame that ran, which is the length of the match, its hash, and the result the person had: won, lost, or none when the match was left before it was decided and for a spectator. The list fields do not take part in playback. A recording that ended with a crash has no closing record and plays as far as it goes.

A match of 30 minutes with 8 people at 60 frames a second takes about 2 to 5 MB: 60 to 120 orders a minute from each, given to groups, where an order to a group is one event for each unit. About 40 KB of that are state hashes. In a report it deflates to between 0.3 and 0.6 MB. The numbers are worked out from made-up orders in the real record form, not measured in such a match. A report leaves out a recording of more than 8 MB.

A replay can come from anyone. The reader checks every length against the bytes that are there, the fields and the map are held to 16 MB each and the file to 256 MB, and a damaged file is refused with a message. A launch text that asks for a campaign mission or a saved game is refused. The events run through the checks that events from the network go through, and types that are not part of a match are skipped.

The recording does not use the saved game format or the network protocol. Any change to a field of the file bumps `ReplayFile::REVISION`, and a build refuses a replay of another revision. Revision 2 added the list fields and the result. Revision 3 added network matches, the map, the seats' details, the mark and the short numbers, so replays of revision 2 do not play.

## Testing

`tests/replay/record-skirmish.txt` plays a short skirmish on `XMP29U2.MAP` with orders that go through the event queue, and `tests/replay/playback-skirmish.txt` plays the result back. Run them one after the other with `scripts/run_autotest.ps1`, from our workspace outside this repository, in the same build, as the headers of the scripts show. `tests/replayfile` is a contract test of the file format with damaged and cut files, and `tests/replaylist` pins the list and which files are deleted to make room.

`tests/replay/net-record-a.txt` and `net-record-b.txt` record both sides of a network match under `scripts/run_netsync.ps1`, and `net-playback-a.txt` and `net-playback-b.txt` play the two files back. In `net-leave-b.txt` side B leaves the match, and in `net-diverge-b.txt` its game goes another way than side A's.

`tests/replay/record-menu-skirmish.txt` starts a skirmish from the main menu and the skirmish lobby and records it, `playback-menu-skirmish.txt` plays it back, `menu-replays.txt` plays the same recording from the Replays list, and `playback-controls.txt` pauses and speeds up a playback and saves screenshots of the label. Each script's header has its command line. The recording and the playbacks must run in the same build, because a replay names the commit it was made with.

A replay stays in step only while the simulation depends on the recorded events alone. A simulation that depends on the pace of the game, such as the frame rate or the wall clock, plays back differently from the recording. Record and play back at the same game speed to avoid that.
