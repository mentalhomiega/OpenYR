---
key: AutoSaveMinutes
summary: How many minutes of play pass between one automatic save and the next, or zero for none; the host's value counts for every player of a match.
see_also: [AutoSaveInterval]
when_omitted:
  kind: value
  value: "10"
---

A single player mission or skirmish started from the menu saves itself each time this many minutes of play have passed. `0` or a negative value turns automatic saves off.

The interval is play time: the game counts the frames that pass at the speed the game runs at, so [`GameSpeed`](/keys/gamespeed/) does not change how often it saves, and time spent paused or in a menu is not counted. The default is `10`.

An older `RA2MD.INI` holds the interval as [`AutoSaveInterval`](/keys/autosaveinterval/), in frames. When the file has no `AutoSaveMinutes`, the game reads that value once, converts it at 15 frames a second and rounds to the nearest choice, so 5400 becomes 5, 10800 becomes 10 and 21600 becomes 30. The next save writes `AutoSaveMinutes` and drops the old key.

[Automatic saves](/formats/save-games/#automatic-saves) describes the message each save posts, the files the saves rotate through, and what starts the count over.

In a match started from the LAN lobby or an online room, the host's value counts for every player and the other players' values are not used. The host's game turns it into frames at the match's game speed when the match starts, so a change during the match has no effect on it. [Timed saves against other machines](/formats/save-games/#timed-saves-against-other-machines) covers those saves. A game started by a [launch file](/formats/spawn-ini/#automatic-saves) uses the file's interval, in frames, instead, and a file that names none turns automatic saves off.

The **Autosave** list on the Game page of the settings offers Off, 5, 10, 15 and 30 minutes, and lists any other value the file holds under its own number. A change made during a game starts the count over from that frame. In a game started by a launch file, the change is stored for later games and the file's interval stays in use.
