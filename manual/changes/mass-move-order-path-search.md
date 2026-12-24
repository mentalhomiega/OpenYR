---
title: Shorten the pause after a move order to a very large group
category: performance
release: 0.2.0
targets:
- type: system
  id: route-search
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A move order to a very large group stopped the game for a moment, because every unit's way is searched in the frame that takes the order. The searches cost much less now, and units that cannot reach the same place share one proof of that in place of a full search each. Every path is the same as before. With 1,521 units ordered at once, the longest frame falls from about 210 ms to about 113 ms. An order to a place more than a quarter of them cannot reach took about 460 ms and now stays below that.
