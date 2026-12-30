---
title: Attack orders to a large force no longer stop the game for a moment
category: performance
release: 0.2.0
targets:
- type: system
  id: route-search
  effect: changed
credit: [MentalHomiega]
---

A unit out of range looks for a place to fire from and measures the way to each place it considers. For units that avoid threats, each of these measurements searched the map's areas again. The game now remembers them for as long as the house's view of the threats stands, and a search leaves out the areas the unit cannot enter before it asks how dangerous they are. The places and the paths are the same.
