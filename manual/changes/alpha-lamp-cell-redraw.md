---
title: Streaks round lamps when shroud lifts beside them
category: fix
release: 0.2.0
targets:
- type: key
  id: AlphaImage
  effect: changed
credit: [MentalHomiega]
---

The light of a structure or terrain object with an `AlphaImage` keeps its shape when a single cell beside it is redrawn, as when shroud lifts or a crate is taken. It was put on the wrong pixels of the cell and left bright and dark streaks round the lamp.
