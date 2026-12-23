---
title: Say what the waiting for players box does
category: fix
release: 0.2.0
targets:
- type: system
  id: reconnect-dialog
  effect: changed
credit: [MentalHomiega]
---

The box that opens when a network game waits on a player had no heading, unlabelled bars, a button bearing only a player's name that voted to remove them, and a Cancel button that left the match. It is now headed Waiting for players. Each player has a row with their name, the bar, the seconds they have been silent and a Vote to remove button, and Cancel is now Leave Match.
