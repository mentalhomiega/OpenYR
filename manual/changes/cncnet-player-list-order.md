---
title: Keep the player list right when an online room shrinks from nine players to eight
category: fix
release: 0.2.0
targets:
- type: system
  id: network-synchronization
  effect: changed
credit:
- MentalHomiega
---

Guests of an online room could keep an old player list when the room went from nine players to eight within a few seconds, because the older list was sent last.
