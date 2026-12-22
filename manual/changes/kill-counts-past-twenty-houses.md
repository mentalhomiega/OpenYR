---
title: Count kills in matches of more than twenty houses
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit:
- MentalHomiega
---

A house kept its counts of destroyed units and buildings for twenty houses. A match of more houses, such as a LAN game with spectators and many computer players, or a map that lists many houses, wrote past them. The counts now have a place for every house. Saved games of the previous layout still load.
