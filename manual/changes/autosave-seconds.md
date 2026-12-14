---
title: Count the autosave interval in seconds
category: feature
release: 0.2.0
targets:
- type: key
  id: AutoSaveSeconds
  effect: added
- type: key
  id: AutoSaveInterval
  effect: changed
credit:
- MentalHomiega
---

The Autosave list on the Game page now offers Off, 120, 360, 720 and 1440 seconds in place of frame counts. The interval is play time, so the game speed does not change it. `RA2MD.INI` keeps it as `AutoSaveSeconds`; an older file's `AutoSaveInterval` is converted once at 15 frames a second, so nobody loses their choice.
