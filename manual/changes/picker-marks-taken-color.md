---
title: Mark the taken color in the color picker
category: fix
release: 0.2.0
targets:
- type: system
  id: ui-files
  effect: changed
credit: [MentalHomiega]
---

The color picker marks the color another player has with "(in use)". It marks a color that is refused because it is too much like that one with "(too close)". Until now only the similar colors were marked, and the taken one was not.
