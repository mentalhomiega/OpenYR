---
title: Keep the scene zoom when a scripted scene ends
category: feature
release: 0.2.0
targets:
- type: system
  id: map-zoom
  effect: changed
- type: key
  id: ScriptedCameraZoom
  effect: changed
credit:
- MentalHomiega
---

When a scripted scene ends, the view now stays at the zoom the scene set, where it used to return to the player's earlier zoom. A scene zoom further out than a player may zoom is set to the nearest allowed zoom, and Debug mode lifts that limit. The Cinematic zoom for scripted scenes switch moved from the Accessibility page to the Game page.
