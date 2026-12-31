---
title: Let superweapons hear of removed objects after a load
category: fix
release: 0.2.0
targets:
- type: format
  id: save-games
  effect: changed
credit: [MentalHomiega]
---

After a load a superweapon was not told when its placement animation, its house or its type was removed, so it could go on using an object that no longer existed. Superweapons from a save are now told, as in a new game.
