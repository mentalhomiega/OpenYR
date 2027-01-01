---
title: Let people watch a CnCNet match that is already running
category: feature
release: 0.2.0
targets:
- type: command
  id: launch:watch
  effect: added
- type: system
  id: observers
  effect: changed
- type: system
  id: players-window
  effect: changed
- type: format
  id: mod-ini
  effect: changed
credit:
- MentalHomiega
---

The host of a room in the built-in CnCNet lobby can switch on Late Spectators. The game then stays in the list while the match runs, and up to four people who know the password can watch it with the same delay as on a LAN. The stream goes through the tunnel of the match, at 64 KB a second at most for all spectators together. Other CnCNet clients and earlier versions show the game as locked.
