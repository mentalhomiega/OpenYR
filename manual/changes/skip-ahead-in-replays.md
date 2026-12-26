---
title: Skip ahead in a replay
category: feature
release: 0.2.0
targets:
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

A person who watches a replay can skip 1 or 5 minutes ahead or go to a time of the match. In the modern interface the buttons are beside the match clock, and both interfaces have keys: Shift or Control with the numeric keypad's plus key, and Control with G. The label at the top of the view shows how far the skip has come, and the skip can be cancelled.

The game runs every frame on the way, so a replay still ends on the recorded hashes, and a skip in a long match with many players takes a while. A replay does not go backward.
