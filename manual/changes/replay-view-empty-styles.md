---
title: Open the replay view without style warnings in the log
category: fix
release: 0.2.0
targets:
- type: system
  id: replays
  effect: changed
credit: [MentalHomiega]
---

Opening a replay wrote about 100 lines such as "Syntax error parsing inline property declaration 'top: ;'" to the debug log, because the spectator view and the tooltip had no sizes or colors before their first update.
