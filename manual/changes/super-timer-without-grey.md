---
title: Keep drawing a ready super weapon timer when the rules have no Grey color
category: fix
release: 0.2.0
targets:
- type: key
  id: ShowTimer
  effect: changed
credit:
- MentalHomiega
---

A ready [`ShowTimer=yes`](/keys/showtimer/) countdown no longer crashes the game when the rules' `[Colors]` has no `Grey` entry, as in the Mental Omega Gedo Edition rules. The countdown then stays in its owner's color instead of blinking grey. Text drawn in a color the rules do not define uses the first color in `[Colors]`.
