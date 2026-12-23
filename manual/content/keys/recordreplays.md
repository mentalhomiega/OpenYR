---
key: RecordReplays
summary: Records each skirmish and multiplayer match so that it can be played back.
see_also: [PerfLog]
when_omitted:
  kind: value
  value: "no"
---

`RecordReplays=yes` writes a replay of every skirmish and every multiplayer match: LAN games, matches of the built-in online room and matches a launch file (`-SPAWN`) starts. The file is `<map>-<date>-<time>.rep` in the `Replays` folder of the user directory, and it is written as the match is played, so a match that ends in a crash still leaves a replay that plays up to that point.

A replay holds the build, the checksums of the map, rules, art and AI files, the mods, the random seed, the match as launch file text, every order the match executed with its frame, and a hash of the game state every 30 frames. A map that does not come with the game or a mod is kept in the file. Chat and the players' addresses are not. `-REPLAY=<file>`, or Play in the main menu's Replays list, plays it back from that data on one machine, ignores the orders the player gives, and compares the state hashes with the ones recorded.

Campaign missions and resumed saved games are not recorded. The setting does not change the match, and players with and without it can play together. The Record replays switch on the Game tab of the options and the Record switch on the Replays list change the same setting. The replay file also keeps the players' names, the map's title, the length and the result, which the Replays list shows.

When a match ends, the oldest recordings are deleted until at most 50 files and 200 MB are left. A recording that was renamed, or marked with Keep in the Replays list, is never deleted.

A replay plays back only in the build that recorded it, with the same map, rules, art, AI and mods. Any other game refuses it with a message.

```ini title="RA2MD.INI"
[Options]
RecordReplays=yes
```
