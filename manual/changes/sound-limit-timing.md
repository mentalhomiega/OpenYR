---
title: Rank new sounds under Limit at the next audio update, PREDELAY included
category: fix
release: 0.2.0
targets:
- type: key
  id: Limit
  scope: sounds
  effect: changed
- type: key
  id: Control
  scope: sounds
  effect: changed
credit: [MentalHomiega]
---

[`Limit=`](/keys/limit/) is now applied as Yuri's Revenge applies it. A sound with a limit no longer starts the moment it is asked for: the next audio update ranks it with the other copies, and a copy that falls past the limit is refused before it plays, where before it started and was cut with a short fade. A `PREDELAY` sound takes its place in that ranking when it is asked for, not when its delay ends. Sounds without a limit start at once, as before.
