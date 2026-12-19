---
title: A statistics page for the matches you play
category: feature
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

The main menu of the modern interface has a Statistics entry beside Replays. It shows, for this PC only, the games played, won, lost and left and the time played for skirmish, LAN and online games and campaign missions, the favourite country with its games and wins, the best score with its map and date, the units and buildings destroyed and lost, and the last ten matches. The figures are kept in `Statistics.ini` in the user folder and are never sent anywhere. A mod has figures of its own, and the page says which game it shows.

A match counts when it finishes, or when you leave it after two minutes (counted as left, not lost). A spectator's match, a replay, a test run, the menu's background battle and a match a desync ended do not count. A match loaded from a save counts once, when it ends, and a restarted mission counts each time it ends. Reset asks first and forgets the figures of the game shown. A file the game cannot read is kept as `Statistics.ini.damaged`, and the page says so.
