---
title: Refuse an include outside the game's folders
category: fix
release: 0.2.0
targets:
- type: format
  id: ini-syntax
  effect: changed
credit: [MentalHomiega]
---

A map or mod could name a file on another computer or anywhere on the disk in its `[#include]` section, and every player's game opened it. An include with a drive, a server, a leading slash or a `..` part is now passed over and named in the debug log.
