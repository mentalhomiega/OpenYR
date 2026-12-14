---
key: AutoSaveInterval
summary: The old, frame-counted form of AutoSaveSeconds, still read once from an older settings file.
see_also: [GameSpeed]
when_omitted:
  kind: value
  value: "10800"
---

The game no longer writes this key. `RA2MD.INI` now holds the interval in seconds of play as [`AutoSaveSeconds`](/keys/autosaveseconds/). A file that has only this key is read once, converted at 15 frames a second (10800 frames is 720 seconds), and the next save replaces it with `AutoSaveSeconds`.

The old interval counted frames, so a faster [`GameSpeed`](/keys/gamespeed/) saved more often by the clock.
