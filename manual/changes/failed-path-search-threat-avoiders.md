---
title: Skip repeated failed path searches of threat-avoiding units
category: performance
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A unit that avoids threats, such as a computer player's miner, and cannot reach its goal used to search the whole reachable map again at every request. Its failed search is now remembered like that of other units and skipped while every step that was refused stays refused. The unit's behavior is the same. On the Mental Omega mission ASOMNIA, where two miners made such a search about every seven frames, the game logic takes about half the time.
