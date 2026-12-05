---
title: Stop reporting the mission par time keys as unread
category: fix
release: 0.2.0
targets:
- type: key
  id: ParTimeEasy
  effect: added
- type: key
  id: ParTimeMedium
  effect: added
- type: key
  id: ParTimeHard
  effect: added
credit:
- MentalHomiega
---

The manual now lists `ParTimeEasy`, `ParTimeMedium` and `ParTimeHard` in a map's `[Ranking]` section, which the score screen already read. The INI check in the log no longer reports them as keys the engine does not read.
