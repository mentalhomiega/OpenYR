---
title: End a soldier's walk animation when it stops between two steps
category: fix
release: 0.2.0
targets:
- type: system
  id: movement-and-terrain
  effect: changed
credit: [MentalHomiega]
---

A soldier whose destination was cleared on the frame between two steps, by a stop order or a target that came into range, went on playing its walk animation where it stood until its next move, and could not deploy. It now stands still at once, as in Yuri's Revenge.
