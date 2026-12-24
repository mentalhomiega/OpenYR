---
title: Keep the ground under a building that is redrawn every frame
category: performance
release: 0.2.0
targets: []
credit: [MentalHomiega]
---

A building under an Iron Curtain, or one an airstrike attacks, changes its brightness every frame, and each time the tiles, ore, trees and shadows under it were drawn again too. The game now keeps a copy of that ground and draws only the building over it.
