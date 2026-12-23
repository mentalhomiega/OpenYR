---
title: Colours of infantry and vehicles with their own palette
category: fix
release: 0.2.0
targets:
- type: key
  id: Palette
  effect: changed
credit: [MentalHomiega]
---

An infantryman, vehicle or aircraft whose art sets `Palette=` shows its owner's colour on its house-coloured parts and gets darker and brighter with the map's light. It took the colour after the owner's in `[Colors]`, at one brightness, and lost its palette when the owner had the last colour of the list. Yunru in Mental Omega is one.

An object with `Palette=` also no longer shows an earlier match's custom colour.
