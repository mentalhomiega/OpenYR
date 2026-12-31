---
title: Keep a replay running smoothly while it stores a state to go back to
category: performance
release: 0.2.0
targets:
- type: command
  id: ReplayBackOne
  effect: changed
credit:
- MentalHomiega
---

A replay stores the state of the match once a minute, so that the timeline can go back. The game no longer stops for that. It collects the state in short pieces between two frames of the match, while it would otherwise wait, and packs it on another thread.
