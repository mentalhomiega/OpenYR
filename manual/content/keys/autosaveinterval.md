---
key: AutoSaveInterval
summary: The old, frame-counted form of AutoSaveMinutes, still read once from an older settings file.
see_also: [GameSpeed]
when_omitted:
  kind: value
  value: "10800"
---

The game no longer writes this key. `RA2MD.INI` now holds the interval in minutes of play as [`AutoSaveMinutes`](/keys/autosaveminutes/). A file that has only this key is read once, converted at 15 frames a second and rounded to the nearest choice (10800 frames is 12 minutes, which rounds to 10), and the next save replaces it with `AutoSaveMinutes`.

The old interval counted frames, so a faster [`GameSpeed`](/keys/gamespeed/) saved more often by the clock.
