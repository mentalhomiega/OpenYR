---
key: AutoSaveSeconds
summary: How many seconds of play pass between one automatic save and the next in a game started from the menu, or zero for none.
see_also: [AutoSaveInterval]
when_omitted:
  kind: value
  value: "720"
---

A single player mission or skirmish started from the menu saves itself each time this many seconds of play have passed. `0` or a negative value turns automatic saves off.

The interval is play time: the game counts the frames that pass at the speed the game runs at, so [`GameSpeed`](/keys/gamespeed/) does not change how often it saves, and time spent paused or in a menu is not counted. The default, `720`, is twelve minutes.

An older `RA2MD.INI` holds the interval as [`AutoSaveInterval`](/keys/autosaveinterval/), in frames. When the file has no `AutoSaveSeconds`, the game reads that value once and converts it at 15 frames a second, so 5400 becomes 360, 10800 becomes 720 and 21600 becomes 1440, and the next save writes `AutoSaveSeconds` and drops the old key.

[Automatic saves](/formats/save-games/#automatic-saves) describes the message each save posts, the files the saves rotate through, and what starts the count over.

A multiplayer game arranged from the menu makes no timed saves, whatever this value. A game started by a [launch file](/formats/spawn-ini/#automatic-saves) uses the file's interval, in frames, instead, and a file that names none turns automatic saves off.

The **Autosave** list on the Game page of the settings offers Off, 120, 360, 720 and 1440 seconds, and lists any other value the file holds under its own number. A change made during a game starts the count over from that frame. In a game started by a launch file, the change is stored for later games and the file's interval stays in use.
