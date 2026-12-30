---
title: Path searches between map areas cost less
category: performance
release: 0.2.0
targets:
- type: system
  id: route-search
  effect: changed
credit: [MentalHomiega]
---

A path search first looks for a chain of map areas from the start to the goal. The game now also remembers that no such chain exists, where it remembered only the chains it found, and the search itself reads less memory. The paths are the same.
