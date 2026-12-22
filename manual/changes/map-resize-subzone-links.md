---
title: Rebuild the path search graph faster when the playable area changes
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

When a mission opens up more of the map, the graph that path searches use for long routes is rebuilt in about half the time. The graph is the same as before.
