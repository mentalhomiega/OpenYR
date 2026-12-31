---
title: Write timed saves in the background
category: performance
release: 0.2.0
targets:
- type: key
  id: AutoSaveMinutes
  effect: changed
credit:
- MentalHomiega
---

The timed saves of a mission and a skirmish are packed and written to the disk by another thread. The game waits only while the state of the match is collected, as it already did for the saves of a completed objective and of a network match. The message that the game was saved appears once the file is on the disk.
