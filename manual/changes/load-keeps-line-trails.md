---
title: Keep the trails of units and projectiles after a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

The fading line behind a unit or projectile of a `UseLineTrail=yes` type, such as a Jackal's light trail, was gone for the rest of its life once a saved game was loaded. A load now starts the line again.
