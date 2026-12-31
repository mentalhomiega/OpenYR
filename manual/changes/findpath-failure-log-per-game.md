---
title: The debug log names failed path searches again in every game
category: fix
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

The debug log writes the first of a run of equal failed path searches and then one in a thousand. The counts now start afresh with each game, so a second game writes its first failure too, and the lists no longer grow for as long as the program runs.
