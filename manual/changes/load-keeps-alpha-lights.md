---
title: Keep the lights of AlphaImage objects on after a load
category: fix
release: 0.2.0
targets:
- type: key
  id: AlphaImage
  effect: changed
credit: [MentalHomiega]
---

Loading a saved game switched off the light of every object with an `AlphaImage=`, such as the lamps of a night mission. The lights now stay on through a save and load.
