---
title: Allow more than 255 overlay types on a map
category: feature
release: 0.2.0
targets:
- type: system
  id: terrain-keys
  effect: added
credit: [MentalHomiega]
---

A map with `NewINIFormat=5` keeps two bytes for the overlay of each cell, so it can use any of up to 65535 types.
