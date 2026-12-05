---
title: Play an animation's one-shot sound once
category: fix
release: 0.2.0
targets:
- type: key
  id: StartSound
  scope: animtype
  effect: changed
- type: key
  id: Report
  scope: animtype
  effect: changed
- type: key
  id: MoveSound
  effect: changed
credit: [MentalHomiega]
---

A sound that follows an animation, a voxel animation or a moving unit now starts again after it ends only when it is an endless loop: `LOOP` in its `Control=` with `Loop=0`. A one-shot sound plays once, as in Yuri's Revenge. Before, a one-shot sound started again each time it ended or was cut short while the animation lasted or the unit kept moving, so a battle asked for each tank-shot impact again on every update.
