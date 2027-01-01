---
title: Read maps whose overlay layer has two bytes for each cell
category: feature
release: 0.2.0
targets:
- type: key
  id: NewINIFormat
  effect: changed
credit: [MentalHomiega]
---

A map with `NewINIFormat=5` in `[Basic]` can hold overlay types whose number is above 255, as with Phobos. The game reads such maps. Maps it writes keep one byte for each cell.
