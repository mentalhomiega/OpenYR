---
title: Improved Computer AI rebuilds its last war factory and refinery under attack
category: fix
release: 0.2.0
targets:
- type: system
  id: ai-base-building
  effect: changed
credit: [MentalHomiega]
---

The Improved Computer AI starts on a new war factory or refinery at once when it has lost its last one. It used to wait until no structure of the base had been hit for `AIRestrictReplaceTime` frames, and under steady raids it stayed without tanks for the rest of the match.
