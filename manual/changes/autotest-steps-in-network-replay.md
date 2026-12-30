---
title: Run test steps in the replay of a network match
category: internal
release: 0.2.0
targets:
- type: system
  id: replays
  effect: changed
credit: [MentalHomiega]
---

A test script can use the steps that change the match while the replay of a network match plays. Before, they were refused as in a match against players who run no test, although a replay has no other players.
