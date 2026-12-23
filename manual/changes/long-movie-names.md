---
title: Movie names longer than 15 characters
category: fix
release: 0.2.0
targets:
- type: format
  id: vqa
  effect: changed
credit: [MentalHomiega]
---

A movie listed in `[Movies]` with a name of 16 or more characters now plays. The game used to write its file name past the end of a buffer, which could end the game.
