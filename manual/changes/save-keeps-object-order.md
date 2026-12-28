---
title: Keep the order of the objects across a save and load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
breaking: false
credit:
- MentalHomiega
---

A loaded match goes on more closely to how it would have gone without the save. A destroyed object tells the others in the order they were made, and those that aimed at it then draw a random time until they look for a new target. A load put all vehicles before all soldiers, so these times came out differently. Save games now store the order.
