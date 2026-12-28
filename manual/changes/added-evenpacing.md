---
title: Keep players level in network matches
category: feature
release: 0.2.0
targets:
- type: key
  id: EvenPacing
  effect: added
credit:
- FridgeRr
---

`EvenPacing=yes` in the `[Options]` section of `RA2MD.INI` slows your PC by 1 to 4 ms a frame while it runs ahead of the other players, so that short hitches and lost packets on their side no longer stop it. It is off by default and does not change what happens in the match.
