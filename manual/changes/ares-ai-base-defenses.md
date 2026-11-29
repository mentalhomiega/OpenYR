---
title: Read the Ares AI base defense keys per side
category: feature
release: 0.2.0
targets:
- type: key
  id: AI.BaseDefenses
  effect: added
- type: key
  id: AI.BaseDefenseCounts
  effect: added
credit: [MentalHomiega]
---

A side can give its computer players their own base defense list with `AI.BaseDefenses` and their own defense counts per difficulty with `AI.BaseDefenseCounts`, in place of the `[AI]` and `[General]` lists for its place in `[Sides]`. A fourth or later side can use the counted plan this way. Sides without the keys plan as before.
