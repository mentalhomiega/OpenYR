---
title: Draw range rings on the graphics card
category: performance
release: 0.2.0
targets:
- type: system
  id: high-frame-rate-drawing
  effect: changed
breaking: false
credit:
- MentalHomiega
---

The range ring round a selected object, a building being placed or a superweapon target is drawn on the graphics card. Every picture with a ring in view was drawn by the processor before, which slowed the game down while such an object was selected.
