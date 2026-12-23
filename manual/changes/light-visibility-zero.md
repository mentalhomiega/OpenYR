---
title: Structure light with a range of 0
category: fix
release: 0.2.0
targets:
- type: key
  id: LightVisibility
  effect: changed
credit: [MentalHomiega]
---

A lit structure whose `LightVisibility` is 0 gives no light. A map or mod that set it with `LightIntensity` above 0 ended the game as soon as the light came on.
