---
title: Keep the display settings the rules force after loading a save
category: fix
release: 0.2.0
targets:
- type: key
  id: EffectsOverBuildings
  effect: changed
- type: key
  id: KeepMoviesPlaying
  effect: changed
credit: [MentalHomiega]
---

`EffectsOverBuildings=` and `KeepMoviesPlaying=` in the rules or a mod stopped working once a saved game was loaded, and the player's own settings took over until the next mission. A loaded game now reads both from the rules and the map again.
