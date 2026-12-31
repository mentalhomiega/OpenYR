---
title: Show voxel debris that borrows a model
category: fix
release: 0.2.0
targets:
- type: key
  id: ShareSource
  effect: changed
credit: [MentalHomiega]
---

Voxel debris that borrows the body, turret or barrel of another type with `ShareSource` was invisible, since the name of that type was looked up in a list that holds no types. It shows now, and a saved game keeps what they borrow. Debris in a save of an earlier release stays invisible.
