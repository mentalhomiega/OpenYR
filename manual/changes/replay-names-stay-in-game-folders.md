---
title: Keep a replay from opening files outside the game's folders
category: fix
release: 0.2.0
targets:
- type: format
  id: spawn-ini
  effect: changed
credit:
- MentalHomiega
---

A replay from somebody else could name a map, a scenario or a loading picture on another computer or anywhere on the disk, and the game opened it. The Replays list did so as soon as it was opened. Such a replay is now refused, and while a replay plays the game finds files only in its own folders. A replay's `CustomLoadScreen` is no longer read. Replays recorded on custom maps and with mods play as before.
