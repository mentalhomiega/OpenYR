---
title: End the zoom of a scripted scene with its game
category: fix
release: 0.2.0
targets:
- type: system
  id: map-zoom
  effect: changed
credit: [MentalHomiega]
---

A scripted scene sets the map zoom, and that zoom stayed for the next mission or match when the player had not zoomed since. The next game now starts at the zoom the player had before the scene. Leaving a game during the chronoshift screen effect no longer plays the effect again in the next game.
