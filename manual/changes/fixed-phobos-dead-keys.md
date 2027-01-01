---
title: Fix two Phobos keys that did nothing
category: fix
release: 0.2.0
targets:
- type: key
  id: CreateUnit.RemapAnim
  effect: changed
- type: key
  id: Deploy.NoPassenger
  effect: changed
credit: [MentalHomiega]
---

`CreateUnit.RemapAnim` draws the animation in the color of its owner. A vehicle with `Deploy.NoPassenger` and no deploying animation deploys once it is empty.
