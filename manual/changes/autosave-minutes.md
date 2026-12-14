---
title: Count the autosave interval in minutes
category: feature
release: 0.2.0
targets:
- type: key
  id: AutoSaveMinutes
  effect: added
- type: key
  id: AutoSaveInterval
  effect: changed
credit:
- MentalHomiega
---

The Autosave list on the Game page now offers Off, 5, 10, 15 and 30 minutes in place of frame counts. The interval is play time, so the game speed does not change it, and the default is 10 minutes. `RA2MD.INI` keeps it as `AutoSaveMinutes`; an older file's `AutoSaveInterval` is converted once at 15 frames a second and rounded to the nearest choice, so nobody loses their choice.
