---
title: Go to any moment of a replay
category: feature
release: 0.2.0
targets:
- type: command
  id: ReplayBackOne
  effect: added
- type: command
  id: ReplaySkipOne
  effect: added
- type: command
  id: ReplaySkipFive
  effect: added
- type: command
  id: ReplayGoTo
  effect: added
credit: [MentalHomiega]
---

A person who watches a replay can go to any moment of the match, earlier or later. In the modern interface a timeline at the bottom shows the whole match, and a click or a drag on it goes to that moment. Beside the match clock are buttons to go back 1 minute, skip 1 or 5 minutes ahead, or type a time. Both interfaces have keys: Shift with the numeric keypad's minus or plus key, Control with plus, and Control with G. The label at the top of the view shows how far a skip has come, and the skip can be cancelled.

The game runs every frame on the way ahead, so a replay still ends on the recorded hashes, and a long skip in a match with many players takes a while. To go back, the game returns to a state of the match it kept in memory and runs from there. A match that is watched live only goes forward.
