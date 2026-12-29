---
title: Soldiers and animations out of view cost less
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

After each game frame the game writes down what the drawing needs to know of every soldier and animation. For those out of view it now notes the place alone, and fills in the rest when the view moves over them. The picture is the same.
