---
title: Fix a freeze when a transport with a jumpjet passenger is destroyed
category: fix
release: 0.2.0
targets:
- type: key
  id: OpenTopped
  effect: changed
credit: [MentalHomiega]
---

The game could freeze when an `OpenTopped=yes` vehicle was destroyed with a passenger inside that moves like a jumpjet, such as the Cyclops Walker of Mental Omega. The passenger stayed in the list of objects to draw after it was deleted.
