---
title: Add particle systems on animations and the trail delay of voxel debris
category: feature
release: 0.2.0
targets:
- type: system
  id: animation-settings
  effect: changed
- type: key
  id: AttachedSystem
  scope: animtype
  effect: added
- type: key
  id: Trailer.SpawnDelay
  effect: added
credit: [MentalHomiega]
---

An animation can carry a particle system, and the trail of voxel debris can have its own spacing. [Animations of Phobos mods](/systems/animation-settings/#particles-and-trails) describes the keys.
