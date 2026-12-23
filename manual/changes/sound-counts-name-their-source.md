---
title: Sound counts name what played the sound
category: internal
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The debug log's sound counts now give, for each sound, the source line that last asked for it and the cell when the sound has a place. A player's report and the loading of a saved game write the counts at once, with every sound started since the last count, so a report made while a sound repeats shows what plays it.
