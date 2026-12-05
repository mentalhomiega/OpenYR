---
title: Limit what a weapon fires at (CanTarget, CanTargetHouses)
category: feature
release: 0.2.0
targets:
- type: key
  id: CanTarget
  effect: added
- type: key
  id: CanTargetHouses
  effect: added
credit: [MentalHomiega]
---

A weapon's `CanTarget` and `CanTargetHouses` now limit the targets and target owners it fires at, as Phobos does, and an object with two weapons uses the other against a target one of them refuses. Weapons that leave the keys out fire as before.
